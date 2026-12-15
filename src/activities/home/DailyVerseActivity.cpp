#include "DailyVerseActivity.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <GfxRenderer.h>
#include <HalClock.h>
#include <HalStorage.h>
#include <I18n.h>
#include <esp_random.h>

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include "components/UITheme.h"
#include "fontIds.h"

namespace {
constexpr char BIBLE_FILE_PATH[] = "/bible.txt";
constexpr char SELECTION_FILE[]="/.crosspoint/daily-verse-v1.json";
constexpr char SELECTION_TEMP[]="/.crosspoint/daily-verse-v1.tmp";

constexpr const char* BUILTIN_VERSES[] = {
    "สดุดี 23:1 | พระยาห์เวห์ทรงเลี้ยงดูข้าพเจ้าดุจเลี้ยงแกะ ข้าพเจ้าจะไม่ขัดสน | The LORD is my shepherd; I shall not want.",
    "ฟีลิปปี 4:13 | ข้าพเจ้าผจญทุกสิ่งได้โดยพระองค์ผู้ทรงเสริมกำลังข้าพเจ้า | I can do all things through Christ who strengthens me.",
    "สุภาษิต 3:5-6 | จงวางใจในพระยาห์เวห์ด้วยสุดใจของเจ้า และอย่าพึ่งพาความรอบรู้ของตนเอง | Trust in the LORD with all your heart and lean not on your own understanding.",
    "อิสยาห์ 41:10 | อย่ากลัวเลย เพราะเราอยู่กับเจ้า อย่าขยาด เพราะเราเป็นพระเจ้าของเจ้า | Fear not, for I am with you; be not dismayed, for I am your God.",
    "เยเรมีย์ 29:11 | เพราะเรารู้แผนงานที่เรามีไว้สำหรับพวกเจ้า เป็นแผนงานเพื่อสวัสดิภาพไม่ใช่เพื่อทุกขภาพ | For I know the plans I have for you, plans for welfare and not for evil.",
    "มัทธิว 11:28 | บรรดาผู้ทำงานเหน็ดเหนื่อยและแบกภาระหนัก จงมาหาเรา และเราจะให้ท่านทั้งหลายหายเหนื่อยเป็นสุข | Come to me, all who labor and are heavy laden, and I will give you rest.",
    "โรม 8:28 | พระเจ้าทรงช่วยคนที่รักพระองค์ให้เกิดผลอันดีในทุกสิ่ง | For those who love God all things work together for good.",
    "โยชูวา 1:9 | จงเข้มแข็งและกล้าหาญเถิด อย่าครั่นคร้ามหรือตกใจเลย เพราะพระเจ้าของเจ้าสถิตอยู่กับเจ้าทุกแห่งที่เจ้าไป | Be strong and courageous. Do not be frightened, for the LORD your God is with you wherever you go.",
    "สดุดี 119:105 | พระวจนะของพระองค์เป็นโคมสำหรับเท้าของข้าพระองค์ และเป็นความสว่างแก่ทางของข้าพระองค์ | Your word is a lamp to my feet and a light to my path.",
    "1 โครินธ์ 13:4 | ความรักนั้นก็อดทนนานและกระทำคุณให้ ความรักไม่อิจฉา ไม่อวดตัว ไม่หยิ่งผยอง | Love is patient and kind; love does not envy or boast; it is not arrogant."
};

constexpr int BUILTIN_VERSE_COUNT = static_cast<int>(sizeof(BUILTIN_VERSES) / sizeof(BUILTIN_VERSES[0]));

template <typename T, typename = void>
struct HasFileSize : std::false_type {};
template <typename T>
struct HasFileSize<T, std::void_t<decltype(std::declval<T&>().fileSize())>> : std::true_type {};

template <typename T, typename = void>
struct HasSize : std::false_type {};
template <typename T>
struct HasSize<T, std::void_t<decltype(std::declval<T&>().size())>> : std::true_type {};

template <typename T>
uint32_t getHalFileSize(T& file) {
  if constexpr (HasFileSize<T>::value) {
    return static_cast<uint32_t>(file.fileSize());
  } else if constexpr (HasSize<T>::value) {
    return static_cast<uint32_t>(file.size());
  } else {
    if (!file.seek(0) || file.read() < 0) return 0;
    uint32_t lo = 0;
    uint32_t hi = 1;
    constexpr uint32_t MAX_SCAN = 32u * 1024u * 1024u;
    while (hi < MAX_SCAN) {
      if (!file.seek(hi) || file.read() < 0) break;
      lo = hi;
      hi <<= 1;
    }
    while (lo + 1 < hi) {
      const uint32_t mid = lo + (hi - lo) / 2;
      if (file.seek(mid) && file.read() >= 0) {
        lo = mid;
      } else {
        hi = mid;
      }
    }
    file.seek(0);
    return lo + 1;
  }
}

uint32_t hashUint32(uint32_t x) {
  x ^= x >> 16;
  x *= 0x7feb352du;
  x ^= x >> 15;
  x *= 0x846ca68bu;
  x ^= x >> 16;
  return x;
}

bool readLineTracked(HalFile& file, uint32_t& pos, std::string& outLine) {
  outLine.clear();
  bool gotAny = false;
  while (true) {
    const int c = file.read();
    if (c < 0) break;
    pos++;
    gotAny = true;
    if (c == '\n') break;
    if (c == '\r') continue;
    if (outLine.size() < 2560) {
      outLine.push_back(static_cast<char>(c));
    }
  }
  if (outLine.size() >= 3 && static_cast<uint8_t>(outLine[0]) == 0xEF &&
      static_cast<uint8_t>(outLine[1]) == 0xBB && static_cast<uint8_t>(outLine[2]) == 0xBF) {
    outLine.erase(0, 3);
  }
  return gotAny;
}

bool isVerseLine(const std::string& line) {
  for (char ch : line) {
    if (ch == ' ' || ch == '\t') continue;
    return ch != '#';
  }
  return false;
}

std::string trimStr(const std::string& s) {
  size_t start = 0;
  while (start < s.size() && (s[start] == ' ' || s[start] == '\t')) start++;
  size_t end = s.size();
  while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t')) end--;
  return s.substr(start, end - start);
}
}  // namespace

void DailyVerseSource::initSource() {
  usingSdFile = false;
  sourcePath_=Storage.exists(BIBLE_FILE_PATH)?BIBLE_FILE_PATH:"/bible/kjv-v1/daily.txt";
  sdFileSize = 0;
  currentOffset = 0;
  nextOffset = 0;

  HalFile file;
  if (Storage.openFileForRead("VRS", sourcePath_, file)) {
    sdFileSize = getHalFileSize(file);
    file.close();
    if (sdFileSize > 0) {
      usingSdFile = true;
    }
  }
}

void DailyVerseSource::parseLine(const std::string& line) {
  currentRef.clear();
  currentText1.clear();
  currentText2.clear();

  const size_t firstBar = line.find('|');
  if (firstBar == std::string::npos) {
    currentText1 = trimStr(line);
    return;
  }

  currentRef = trimStr(line.substr(0, firstBar));
  const size_t secondBar = line.find('|', firstBar + 1);
  if (secondBar == std::string::npos) {
    currentText1 = trimStr(line.substr(firstBar + 1));
  } else {
    currentText1 = trimStr(line.substr(firstBar + 1, secondBar - firstBar - 1));
    currentText2 = trimStr(line.substr(secondBar + 1));
  }
}

void DailyVerseSource::loadBuiltinVerse(int index) {
  builtinIndex = ((index % BUILTIN_VERSE_COUNT) + BUILTIN_VERSE_COUNT) % BUILTIN_VERSE_COUNT;
  parseLine(BUILTIN_VERSES[builtinIndex]);
}

bool DailyVerseSource::loadSdVerseAt(uint32_t offset, bool alignToNextLine) {
  if (!usingSdFile || sdFileSize == 0) return false;

  HalFile file;
  if (!Storage.openFileForRead("VRS", sourcePath_, file)) {
    usingSdFile = false;
    loadBuiltinVerse(builtinIndex);
    return false;
  }

  if (offset >= sdFileSize) {
    offset = 0;
    alignToNextLine = false;
  }

  bool wrapped = false;
  std::string line;

  for (int pass = 0; pass < 2; ++pass) {
    uint32_t pos = offset;
    if (!file.seek(pos)) {
      file.close();
      return false;
    }

    if (alignToNextLine && pos > 0) {
      while (true) {
        const int c = file.read();
        if (c < 0) {
          pos = sdFileSize;
          break;
        }
        pos++;
        if (c == '\n') break;
      }
    }

    while (true) {
      const uint32_t lineStart = pos;
      if (!readLineTracked(file, pos, line)) break;
      if (isVerseLine(line)) {
        currentOffset = lineStart;
        nextOffset = (pos < sdFileSize) ? pos : 0;
        parseLine(line);
        file.close();
        return true;
      }
    }

    if (wrapped || offset == 0) break;
    wrapped = true;
    offset = 0;
    alignToNextLine = false;
  }

  file.close();
  return false;
}

void DailyVerseSource::loadSdPrevVerse() {
  if (!usingSdFile || sdFileSize == 0) return;

  HalFile file;
  if (!Storage.openFileForRead("VRS", sourcePath_, file)) {
    usingSdFile = false;
    loadBuiltinVerse(builtinIndex);
    return;
  }

  const uint32_t targetEnd = (currentOffset > 0) ? currentOffset : sdFileSize;
  constexpr uint32_t WINDOW_STEPS[] = {3072, 8192, 16384};

  uint32_t foundStart = 0;
  bool found = false;
  std::string line;

  for (uint32_t window : WINDOW_STEPS) {
    const uint32_t start = (targetEnd > window) ? (targetEnd - window) : 0;
    uint32_t pos = start;
    if (!file.seek(pos)) break;

    if (start > 0) {
      while (pos < targetEnd) {
        const int c = file.read();
        if (c < 0) break;
        pos++;
        if (c == '\n') break;
      }
    }

    while (pos < targetEnd) {
      const uint32_t lineStart = pos;
      if (!readLineTracked(file, pos, line)) break;
      if (lineStart < targetEnd && isVerseLine(line)) {
        foundStart = lineStart;
        found = true;
      }
    }

    if (found || start == 0) break;
  }

  file.close();

  if (found) {
    loadSdVerseAt(foundStart, false);
  } else {
    loadSdVerseAt(0, false);
  }
}

void DailyVerseSource::loadSdRandomVerse() {
  if (!usingSdFile || sdFileSize == 0) return;
  const uint32_t rnd = esp_random() % sdFileSize;
  if (!loadSdVerseAt(rnd, rnd > 0)) {
    usingSdFile = false;
    loadBuiltinVerse(builtinIndex);
  }
}

void DailyVerseSource::selectInitialVerse() {
  time_t now = time(nullptr);
  time_t rtcNow;
  if (halClock.utcNow(rtcNow) && rtcNow >= 1704067200) now = rtcNow;
  struct tm timeinfo{};
  localtime_r(&now, &timeinfo);
  const bool hasValidDate = (timeinfo.tm_year + 1900 >= 2024);

  if (usingSdFile && sdFileSize > 0) {
    uint32_t offset = 0;
    if (hasValidDate) {
      const uint32_t daySeed =
          static_cast<uint32_t>(timeinfo.tm_year + 1900) * 512u + static_cast<uint32_t>(timeinfo.tm_yday);
      offset = hashUint32(daySeed) % sdFileSize;
    } else {
      offset = 0; // Stable shared fallback until a valid local date is available.
    }
    if (loadSdVerseAt(offset, offset > 0)) {
      return;
    }
    usingSdFile = false;
  }

  if (hasValidDate) {
    loadBuiltinVerse(timeinfo.tm_yday % BUILTIN_VERSE_COUNT);
  } else {
    loadBuiltinVerse(0);
  }
}

int DailyVerseSource::dayKey(){
  time_t now=time(nullptr),rtc;
  if(halClock.utcNow(rtc)&&rtc>=1704067200)now=rtc;
  tm t{};if(now<1704067200||!localtime_r(&now,&t))return 0;
  return (t.tm_year+1900)*512+t.tm_yday;
}
int DailyVerseSource::sourceKind()const{
  return !usingSdFile?0:std::string_view(sourcePath_)==BIBLE_FILE_PATH?1:2;
}
const char* DailyVerseSource::modeLabel()const{
  const bool th=I18N.getLanguage()==Language::TH;
  switch(mode_){
    case dailyVerse::Mode::Sleep:return th?"สุ่มเมื่อพักจอ":"Every scripture sleep";
    case dailyVerse::Mode::Fixed:return th?"ปิด (คงข้อเดิม)":"Off / keep verse";
    default:return th?"ทุกวัน":"Daily";
  }
}
bool DailyVerseSource::saveCurrent(bool pending){
  const int kind=sourceKind();
  JsonDocument d;d["version"]=1;d["mode"]=static_cast<unsigned>(mode_);
  d["day"]=loadedDay_;d["source"]=kind;d["size"]=kind?sdFileSize:0u;
  d["offset"]=kind?currentOffset:static_cast<uint32_t>(builtinIndex);
  d["pending"]=pending;
  String raw;serializeJson(d,raw);
  if(d.overflowed()||raw.length()!=measureJson(d)||raw.length()>512||
     !Storage.ensureDirectoryExists("/.crosspoint")||!Storage.writeFile(SELECTION_TEMP,raw))return false;
  if(!Storage.replaceFile(SELECTION_TEMP,SELECTION_FILE)){Storage.remove(SELECTION_TEMP);return false;}
  pendingManual_=pending;return true;
}
void DailyVerseSource::loadDaily(bool enteringSleep){
  initSource();loadedDay_=dayKey();mode_=dailyVerse::Mode::Daily;pendingManual_=false;
  std::string raw;JsonDocument d;bool restored=false;
  if(Storage.readFileToString("VRS",SELECTION_FILE,512,raw)&&!deserializeJson(d,raw)&&d["version"]==1){
    mode_=dailyVerse::mode(d["mode"]|0u);
    const int savedDay=d["day"]|0,savedSource=d["source"]|-1;
    const uint32_t size=d["size"]|0u,offset=d["offset"]|UINT32_MAX;
    const int kind=sourceKind();
    if(dailyVerse::retain(mode_,savedDay,loadedDay_)&&dailyVerse::compatible(kind,kind?sdFileSize:0u,offset,savedSource,size)){
      if(kind==0){loadBuiltinVerse(static_cast<int>(offset));restored=true;}
      else restored=loadSdVerseAt(offset,false)&&usingSdFile&&currentOffset==offset;
      if(restored)pendingManual_=d["pending"]|false;
    }
  }
  if(!restored)selectInitialVerse();
  // Only a real sleep render consumes the manual selection or advances it.
  // Preview and ordinary loads never write or change the chosen verse.
  if(enteringSleep&&mode_==dailyVerse::Mode::Sleep){
    if(pendingManual_)saveCurrent(false);
    else if(dailyVerse::rotateOnSleep(mode_,false,false))randomize(false);
  }
}
bool DailyVerseSource::randomize(bool manual){
  const auto oldRef=currentRef,oldThai=currentText1,oldEnglish=currentText2;
  const auto oldOffset=currentOffset,oldNext=nextOffset;
  const int oldBuiltin=builtinIndex;const bool oldSd=usingSdFile;
  auto same=[&]{return currentRef==oldRef&&currentText1==oldThai&&currentText2==oldEnglish;};
  if(usingSdFile){
    // Bounded attempts; if random lands on the same line, try its successor.
    for(int i=0;i<4&&same()&&usingSdFile;++i)loadSdRandomVerse();
    if(same()&&usingSdFile)loadSdVerseAt(oldNext,false);
  }else{
    const int step=1+static_cast<int>(esp_random()%(BUILTIN_VERSE_COUNT-1));
    loadBuiltinVerse(builtinIndex+step);
  }
  // Preserve the active source if the card disappeared or the scan failed.
  if(oldSd&&!usingSdFile){
    currentRef=oldRef;currentText1=oldThai;currentText2=oldEnglish;currentOffset=oldOffset;nextOffset=oldNext;builtinIndex=oldBuiltin;usingSdFile=oldSd;return false;
  }
  if(saveCurrent(manual))return true;
  currentRef=oldRef;currentText1=oldThai;currentText2=oldEnglish;currentOffset=oldOffset;nextOffset=oldNext;builtinIndex=oldBuiltin;usingSdFile=oldSd;return false;
}
bool DailyVerseSource::cycleMode(){
  const auto previous=mode_;mode_=dailyVerse::next(mode_);
  if(saveCurrent(true))return true;
  mode_=previous;return false;
}
bool DailyVerseSource::persistSelection(){
  if(saveCurrent(true))return true;
  loadDaily();return false;
}
void DailyVerseActivity::onEnter() {
  Activity::onEnter();
  loadDaily();
  page_=0;saveFailed_=false;
  requestUpdate();
}

void DailyVerseActivity::loop() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    onGoHome(HomeMenuItem::DAILY_VERSE);
    return;
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Left) ||
      mappedInput.wasReleased(MappedInputManager::Button::Up)) {
    if (usingSdFile) {
      loadSdPrevVerse();
    } else {
      loadBuiltinVerse(builtinIndex - 1);
    }
    saveFailed_=!persistSelection();page_=0;
    requestUpdate();
    return;
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Right) ||
      mappedInput.wasReleased(MappedInputManager::Button::Down)) {
    if (usingSdFile) {
      loadSdVerseAt(nextOffset, false);
    } else {
      loadBuiltinVerse(builtinIndex + 1);
    }
    saveFailed_=!persistSelection();page_=0;
    requestUpdate();
    return;
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    if(page_+1<pageCount_){++page_;requestUpdate();return;}
    page_=0;
    saveFailed_=!randomize();
    requestUpdate();
  }
}

void DailyVerseActivity::render(RenderLock&&) {
  renderer.clearScreen();
  const auto& m=UITheme::getInstance().getMetrics();
  const auto safe=UITheme::getInstance().getScreenSafeArea(renderer,true);
  const int x=safe.x+12, width=safe.width-24;
  const int small=renderer.getLineHeight(UI_10_FONT_ID);
  const int line=renderer.getLineHeight(UI_12_FONT_ID)+4;
  int y=safe.y+m.topPadding+m.headerHeight+8;
  const int bottom=safe.y+safe.height-8;
  GUI.drawHeader(renderer,Rect{0,m.topPadding,renderer.getScreenWidth(),m.headerHeight},
                 tr(STR_DAILY_VERSE),nullptr,false);
  const auto ref=currentRef.empty()?std::string(tr(STR_BIBLE_HOME)):currentRef;
  UITheme::drawCenteredWrappedText(renderer,Rect{x,y,width,2*small},UI_10_FONT_ID,ref.c_str(),2);
  y+=2*small+8;
  renderer.drawLine(x,y,x+width,y,1,true);
  y+=10;
  // Both languages use the larger UI face; never shrink long verses.
  // Source records are bounded to 2560 bytes. Paginate wrapped lines
  // instead of silently clipping at the bottom of the screen.
  auto lines=renderer.wrappedText(UI_12_FONT_ID,currentText1.c_str(),width,256);
  if(!currentText2.empty()){
    if(!lines.empty())lines.emplace_back("");
    auto english=renderer.wrappedText(UI_12_FONT_ID,currentText2.c_str(),width,256);
    lines.insert(lines.end(),std::make_move_iterator(english.begin()),std::make_move_iterator(english.end()));
  }
  const int perPage=std::max(1,(bottom-y-small-4)/std::max(1,line));
  pageCount_=std::max(1,(static_cast<int>(lines.size())+perPage-1)/perPage);
  page_=std::clamp(page_,0,pageCount_-1);
  for(int i=page_*perPage;i<static_cast<int>(lines.size())&&i<(page_+1)*perPage&&y+line<=bottom-small;++i){
    renderer.drawText(UI_12_FONT_ID,x,y,lines[i].c_str());
    y+=line;
  }
  char page[32];snprintf(page,sizeof(page),"%d / %d",page_+1,pageCount_);
  UITheme::drawCenteredText(renderer,Rect{x,bottom-small,width,small},UI_10_FONT_ID,bottom-small,saveFailed_?tr(STR_POCKET_SAVE_ERROR):page);
  const auto labels=mappedInput.mapLabels(tr(STR_BACK),page_+1<pageCount_?tr(STR_NEXT_PAGE):tr(STR_VERSE_RANDOM),tr(STR_DIR_LEFT),tr(STR_DIR_RIGHT));
  GUI.drawButtonHints(renderer,labels.btn1,labels.btn2,labels.btn3,labels.btn4);
  renderer.displayBuffer();
}
