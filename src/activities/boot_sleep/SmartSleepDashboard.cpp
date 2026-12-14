#include "SmartSleepDashboard.h"

#include <Arduino.h>
#include <Bitmap.h>
#include "RecentBooksStore.h"
#include "util/BookProgress.h"
#include <ArduinoJson.h>
#include <GfxRenderer.h>
#include <HalClock.h>
#include <HalDisplay.h>
#include <I18n.h>
#include <HalPowerManager.h>
#include <HalStorage.h>
#include <WiFi.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <string>

#include "CrossPointSettings.h"
#include "activities/home/DailyVerseActivity.h"
#include "fontIds.h"
#include "components/UITheme.h"
#include "sync/ReadingSessionLog.h"
#include "sync/ReadingStatsModel.h"
#include "activities/home/BiblePlanModel.h"
#include "activities/home/PocketModels.h"
#include "network/HttpDownloader.h"

namespace smartSleep {
namespace {
constexpr char CONFIG[] = "/weather.json";
constexpr char PREFS[] = "/.crosspoint/calm-dashboard-v1.json";
constexpr char CACHE[] = "/.crosspoint/dashboard-weather.json";
constexpr char ATTEMPT[] = "/.crosspoint/dashboard-weather-attempt.json";
constexpr long REFRESH_SECONDS = 3 * 3600;
constexpr long RETRY_SECONDS = 30 * 60;
constexpr time_t MIN_DATE = 1704067200;
constexpr size_t MAX_BODY = 4096;

struct Location {
  double lat = 0;
  double lon = 0;
  std::string name;
};
struct ForecastDay {
  std::string date;
  float high = 0, low = 0;
  int rain = 0, code = 0;
};
struct CachedWeather {
  time_t fetched = 0;
  float temp = 0;
  int code = 0;
  ForecastDay days[7];
  int count = 0;
};

time_t utcNow() {
  time_t rtc;
  if (halClock.utcNow(rtc) && rtc >= MIN_DATE) return rtc;
  return time(nullptr);
}

bool readJson(const char* path, JsonDocument& doc) {
  std::string raw;
  return Storage.readFileToString("DASH", path, MAX_BODY, raw) &&
         !deserializeJson(doc, raw);
}

bool writeJson(const char* path, const JsonDocument& doc) {
  String raw;
  serializeJson(doc, raw);
  if (doc.overflowed() || raw.length() != measureJson(doc) || raw.length() > MAX_BODY) return false;
  const std::string tmp = std::string(path) + ".tmp";
  if (!Storage.ensureDirectoryExists("/.crosspoint") || !Storage.writeFile(tmp.c_str(), raw)) return false;
  if (Storage.replaceFile(tmp.c_str(), path)) return true;
  Storage.remove(tmp.c_str());
  return false;
}

bool location(Location& loc) {
  JsonDocument doc;
  if (!readJson(CONFIG, doc) || !doc["latitude"].is<double>() || !doc["longitude"].is<double>()) return false;
  loc.lat = doc["latitude"].as<double>();
  loc.lon = doc["longitude"].as<double>();
  if (!std::isfinite(loc.lat) || !std::isfinite(loc.lon) || std::abs(loc.lat) > 90 || std::abs(loc.lon) > 180) return false;
  loc.name = doc["name"] | "Weather";
  if (loc.name.size() > 100) loc.name = "Weather";
  return true;
}

bool matches(const JsonDocument& doc, const Location& loc) {
  return doc["lat"].is<double>() && doc["lon"].is<double>() &&
         std::abs(doc["lat"].as<double>() - loc.lat) < 0.0001 &&
         std::abs(doc["lon"].as<double>() - loc.lon) < 0.0001;
}

bool parseWeather(JsonVariantConst data, CachedWeather& out) {
  const auto current = data["current"];
  const auto daily = data["daily"];
  if (!current["temperature_2m"].is<float>() || !current["weather_code"].is<int>()) return false;
  out.temp = current["temperature_2m"].as<float>();
  out.code = current["weather_code"].as<int>();
  if (!std::isfinite(out.temp) || std::abs(out.temp) > 100 || out.code < 0 || out.code > 99) return false;
  out.count = 0;
  const int count = std::min(7, static_cast<int>(daily["time"].size()));
  if (count < 3) return false;
  for (int i = 0; i < count; ++i) {
    const char* date = daily["time"][i] | "";
    if (strlen(date) != 10 || !daily["temperature_2m_max"][i].is<float>() ||
        !daily["temperature_2m_min"][i].is<float>() || !daily["precipitation_probability_max"][i].is<int>() ||
        !daily["weather_code"][i].is<int>()) return false;
    auto& d = out.days[i];
    d.date = date;
    d.high = daily["temperature_2m_max"][i].as<float>();
    d.low = daily["temperature_2m_min"][i].as<float>();
    d.rain = daily["precipitation_probability_max"][i].as<int>();
    d.code = daily["weather_code"][i].as<int>();
    if (!std::isfinite(d.high) || !std::isfinite(d.low) || std::abs(d.high) > 100 ||
        std::abs(d.low) > 100 || d.low > d.high || d.rain < 0 || d.rain > 100 || d.code < 0 || d.code > 99) return false;
    ++out.count;
  }
  return true;
}

bool cached(const Location& loc, CachedWeather& out) {
  JsonDocument doc;
  if (!readJson(CACHE, doc) || !matches(doc, loc)) return false;
  out.fetched = static_cast<time_t>(doc["fetched"].as<int64_t>());
  return out.fetched >= MIN_DATE && parseWeather(doc["data"].as<JsonVariantConst>(), out);
}

const char* description(int code) {
  const bool th=I18N.getLanguage()==Language::TH;
  if (code == 0) return th?"ท้องฟ้าแจ่มใส":"Clear";
  if (code <= 2) return th?"มีเมฆบางส่วน":"Partly cloudy";
  if (code == 3) return th?"เมฆมาก":"Overcast";
  if (code <= 48) return th?"มีหมอก":"Fog";
  if (code <= 57) return th?"ฝนปรอย":"Drizzle";
  if (code <= 67) return th?"ฝนตก":"Rain";
  if (code <= 77) return th?"หิมะ":"Snow";
  if (code <= 82) return th?"ฝนตกเป็นช่วง":"Showers";
  if (code <= 86) return th?"หิมะตกเป็นช่วง":"Snow showers";
  return th?"พายุฝนฟ้าคะนอง":"Thunderstorms";
}
}  // namespace

calmDashboard::Preferences loadPreferences(){
  calmDashboard::Preferences p;
  JsonDocument d;
  if(readJson(PREFS,d)&&d["version"]==1&&d["mask"].is<uint16_t>()){
    calmDashboard::Preferences q;
    q.mask=d["mask"].as<uint16_t>();q.dark=d["dark"]|false;
    q.buddhist=d["buddhist"]|false;q.home=d["home"]|true;q.carousel=d["carousel"]|true;
    const unsigned theme=d["menuTheme"]|0u;q.menuTheme=static_cast<calmDashboard::MenuTheme>(theme<=3?theme:0);
    const unsigned style=d["carouselStyle"]|0u;q.carouselStyle=static_cast<calmDashboard::CarouselStyle>(style<=5?style:0);
    const unsigned pack=d["contentPack"]|1u,sl=d["sleepStyle"]|0u,vs=d["verseStyle"]|0u;
    q.contentPack=static_cast<personal::Pack>(personal::validPack(pack)?pack:1u);
    q.sleepStyle=static_cast<personal::SleepStyle>(personal::validSleep(sl)?sl:0u);
    q.verseStyle=static_cast<personal::VerseStyle>(personal::validVerse(vs)?vs:0u);
    q.games=d["games"]|true;q.dualEra=d["dualEra"]|true;
    if(q.valid())p=q;
  }
  return p;
}
bool savePreferences(const calmDashboard::Preferences& p){
  if(!p.valid())return false;
  JsonDocument d;d["version"]=1;d["mask"]=p.mask;d["dark"]=p.dark;d["buddhist"]=p.buddhist;d["home"]=p.home;d["carousel"]=p.carousel;d["carouselStyle"]=static_cast<unsigned>(p.carouselStyle);d["menuTheme"]=static_cast<unsigned>(p.menuTheme);
  d["contentPack"]=static_cast<unsigned>(p.contentPack);d["sleepStyle"]=static_cast<unsigned>(p.sleepStyle);d["verseStyle"]=static_cast<unsigned>(p.verseStyle);d["games"]=p.games;d["dualEra"]=p.dualEra;
  return writeJson(PREFS,d);
}
namespace {
int dailyGoal(){
  JsonDocument d;
  if(!readJson("/.crosspoint/reading-goal-v1.json",d))return readingStats::defaultGoal;
  return readingStats::validGoal(d["minutes"]|readingStats::defaultGoal);
}
std::string weatherLine(){
  Location loc; CachedWeather w;
  if(!location(loc)||!cached(loc,w))return tr(STR_CALM_WEATHER_NONE);
  char buf[96];
  const auto now=utcNow();
  snprintf(buf,sizeof(buf),"%.0f C | %s%s",w.temp,loc.name.c_str(),
    now<w.fetched||now-w.fetched>=REFRESH_SECONDS?" *":"");
  return buf;
}
std::string readingLine(){
  const auto now=utcNow();
  if(now<MIN_DATE)return tr(STR_POCKET_SET_CLOCK);
  const auto stat=readingSessionLog::recentSummary(now);
  char buf[100];snprintf(buf,sizeof(buf),"%s: %lu/%d min%s",tr(STR_READING_GOAL),
    (unsigned long)(stat.todaySeconds/60),dailyGoal(),stat.partial?" *":"");
  return buf;
}
void drawLine(GfxRenderer& renderer,int font,int x,int y,int width,const std::string& text){
  if(width<=0)return;
  UITheme::drawCenteredWrappedText(renderer,Rect{x,y,width,renderer.getLineHeight(font)},font,text.c_str(),1);
}
}
// Scale only the ASCII clock glyphs; no new font assets or bitmap allocation.
std::string cachedWeatherSummary(){return weatherLine();}
void renderLargeClock(GfxRenderer& renderer,const char* text,int x,int y,int width,int height){
  if(!text||width<=0||height<=0)return;
  constexpr int font=NOTOSANS_18_FONT_ID;
  constexpr auto style=EpdFontFamily::REGULAR;
  int32_t total=0;int top=0;
  for(const unsigned char* p=reinterpret_cast<const unsigned char*>(text);*p;++p){
    int32_t advance=0;int bearing=0;
    if(!renderer.getCodepointMetrics(font,*p,style,advance,bearing))return;
    total+=advance;top=std::max(top,bearing);
  }
  if(total<=0||top<=0)return;
  const int scale=calmDashboard::clockScale(width,height,total,top);
  if(scale<=0)return;
  const int advance=total*scale/4096;
  int cursor=x+(width-advance)/2;
  const int baseline=y+(height+top*scale/256)/2;
  for(const unsigned char* p=reinterpret_cast<const unsigned char*>(text);*p;++p)
    cursor+=renderer.drawScaledCodepoint(font,*p,style,cursor,baseline,scale);
}
HomeSnapshot loadHomeSnapshot(){
  HomeSnapshot data;const auto prefs=loadPreferences();data.enabled=prefs.home;data.theme=prefs.menuTheme;
  if(!data.enabled)return data;
  const auto now=utcNow();tm local{};char stamp[64];
  if(now>=MIN_DATE&&localtime_r(&now,&local)){
    strftime(stamp,sizeof(stamp),SETTINGS.clockFormat==1?"%I:%M %p":"%H:%M",&local);
    data.clock=stamp;
    snprintf(stamp,sizeof(stamp),"%02d/%02d/%d %s",local.tm_mday,local.tm_mon+1,local.tm_year+1900+(prefs.buddhist?543:0),prefs.buddhist?"BE":"CE");
    data.date=stamp;
  }else{data.clock="--:--";data.date=tr(STR_POCKET_SET_CLOCK);}
  // Minimal Home does not render a verse. Keep SD verse loading in the
  // Bible and explicitly enabled sleep verse widget only.
  data.weather=weatherLine();data.reading=readingLine();
  return data;
}
void renderHomeWidgets(GfxRenderer& renderer,const HomeSnapshot& data,int x,int y,int width,int height){
  if(!data.enabled||width<100||height<1)return;
  const int lh=renderer.getLineHeight(UI_10_FONT_ID);
  const int gap=6, half=(width-gap)/2, topH=lh+12;
  if(height<topH+lh+10)return;
  renderer.drawRoundedRect(x,y,half,topH,1,5,true);
  renderer.drawRoundedRect(x+half+gap,y,width-half-gap,topH,1,5,true);
  drawLine(renderer,UI_10_FONT_ID,x+5,y+6,half-10,data.weather);
  drawLine(renderer,UI_10_FONT_ID,x+half+gap+5,y+6,width-half-gap-10,data.reading);
  const int by=y+topH+gap,bh=height-topH-gap;
  if(bh>=lh+4){
    renderer.drawRoundedRect(x,by,width,bh,1,5,true);
    UITheme::drawCenteredWrappedText(renderer,Rect{x+8,by+3,width-16,bh-6},UI_10_FONT_ID,data.verse.c_str(),std::max(1,(bh-6)/lh));
  }
}
bool beginWeatherRefresh() {
  Location loc;
  if (!location(loc)) return false;
  const time_t now = utcNow();
  // Do not repeatedly wake the radio when there is no trustworthy clock.
  if (now < MIN_DATE) return false;
  CachedWeather weather;
  if (cached(loc, weather) && now >= weather.fetched && now - weather.fetched < REFRESH_SECONDS) return false;
  JsonDocument previous;
  if (readJson(ATTEMPT, previous) && matches(previous, loc)) {
    const auto last = static_cast<time_t>(previous["at"].as<int64_t>());
    if (last >= MIN_DATE && now >= last && now - last < RETRY_SECONDS) return false;
  }
  JsonDocument attempt;
  attempt["lat"] = loc.lat;
  attempt["lon"] = loc.lon;
  attempt["at"] = static_cast<int64_t>(now);
  // If storage fails, don't cause unthrottled network attempts on every sleep.
  return writeJson(ATTEMPT, attempt);
}

bool refreshWeather() {
  if (WiFi.status() != WL_CONNECTED) return false;
  if (ESP.getFreeHeap() < HttpDownloader::MIN_TLS_FREE_HEAP ||
      ESP.getMaxAllocHeap() < HttpDownloader::MIN_TLS_MAX_ALLOC) return false;
  Location loc;
  if (!location(loc)) return false;
  char url[512];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?latitude=%.5f&longitude=%.5f"
           "&current=temperature_2m,weather_code&daily=weather_code,temperature_2m_max,"
           "temperature_2m_min,precipitation_probability_max&timezone=auto&forecast_days=7",
           loc.lat, loc.lon);
  std::string raw;
  if (!HttpDownloader::fetchUrl(url, [&](const uint8_t* bytes, size_t n) {
        if (n > MAX_BODY - raw.size()) return false;
        raw.append(reinterpret_cast<const char*>(bytes), n);
        return true;
      })) return false;
  JsonDocument data;
  CachedWeather parsed;
  if (deserializeJson(data, raw) || !parseWeather(data.as<JsonVariantConst>(), parsed)) return false;
  const time_t now = utcNow();
  if (now < MIN_DATE) return false;
  JsonDocument doc;
  doc["lat"] = loc.lat;
  doc["lon"] = loc.lon;
  doc["fetched"] = static_cast<int64_t>(now);
  doc["data"].set(data.as<JsonVariantConst>());
  return writeJson(CACHE, doc);
}

bool setLocation(const char* name,double lat,double lon) {
  JsonDocument doc;doc["name"]=name;doc["latitude"]=lat;doc["longitude"]=lon;
  return writeJson(CONFIG,doc);
}

void renderForecast(GfxRenderer& renderer,int top,int bottom) {
  Location loc;CachedWeather w;
  const Rect area=UITheme::getInstance().getContentArea(renderer);
  const int x=area.x+12,width=area.width-24;
  const int line=renderer.getLineHeight(UI_10_FONT_ID),body=renderer.getLineHeight(UI_12_FONT_ID);
  const bool th=I18N.getLanguage()==Language::TH;
  int y=top;char buf[100];
  auto center=[&](const char* text){if(y+line<=bottom)renderer.drawCenteredText(UI_10_FONT_ID,y,text);y+=line+4;};
  if(!location(loc)||!cached(loc,w)){center(th?"ยังไม่มีข้อมูลพยากรณ์":"No cached forecast");center(th?"เลือกเมืองและเชื่อม Wi-Fi":"Select city; connect Wi-Fi");return;}
  UITheme::drawCenteredWrappedText(renderer,Rect{x,y,width,body+8},UI_12_FONT_ID,loc.name.c_str(),1);
  y+=body+10;
  const int hero=std::min(100,std::max(body,(bottom-y-(w.count+2)*(line+6))/2));
  snprintf(buf,sizeof(buf),"%.0f C",w.temp);
  if(y+hero+line+8<bottom){
    const int iconSpace=width>=180&&hero>=44?44:0;
    renderLargeClock(renderer,buf,x,y,width-iconSpace,hero);
    if(iconSpace){
      const int ix=x+width-40,iy=y+(hero-32)/2;
      if(w.code<=1){renderer.drawRoundedRect(ix+8,iy+8,16,16,2,8,true);renderer.drawLine(ix+16,iy,ix+16,iy+5,true);renderer.drawLine(ix+16,iy+27,ix+16,iy+32,true);renderer.drawLine(ix,iy+16,ix+5,iy+16,true);renderer.drawLine(ix+27,iy+16,ix+32,iy+16,true);}
      else{renderer.drawRoundedRect(ix+6,iy+4,20,20,1,9,true);renderer.fillRect(ix+1,iy+14,30,13,false);renderer.drawRoundedRect(ix+1,iy+14,30,13,1,6,true);if(w.code>=51)for(int i=0;i<3;++i)renderer.drawLine(ix+8+i*8,iy+28,ix+6+i*8,iy+33,true);}
    }
    y+=hero+3;
  }
  else center(buf);
  center(description(w.code));
  const int row=std::max(1,std::min(52,(bottom-y-2*(line+5))/std::max(1,w.count)));
  if(y+line+4<=bottom){
    renderer.drawLine(x,y,x+width,y,1,true);y+=4;
    renderer.drawText(UI_10_FONT_ID,x,y,th?"วันที่":"Date");
    renderer.drawText(UI_10_FONT_ID,x+width*35/100,y,th?"สูง / ต่ำ":"High / Low");
    renderer.drawText(UI_10_FONT_ID,x+width*78/100,y,th?"ฝน":"Rain");
    y+=line+5;
  }
  for(int i=0;i<w.count&&row>=line&&y+row<=bottom-line-4;++i){
    const auto& d=w.days[i];const int yy=y+(row-line)/2;
    renderer.drawText(UI_10_FONT_ID,x,yy,d.date.c_str()+5);
    snprintf(buf,sizeof(buf),"%.0f / %.0f",d.high,d.low);renderer.drawText(UI_10_FONT_ID,x+width*35/100,yy,buf);
    snprintf(buf,sizeof(buf),"%d%%",d.rain);renderer.drawText(UI_10_FONT_ID,x+width*78/100,yy,buf);
    renderer.drawLine(x,y+row-1,x+width,y+row-1,1,true);y+=row;
  }
  const time_t now=utcNow();
  if(y+line<=bottom)center(now<w.fetched||now-w.fetched>=REFRESH_SECONDS?(th?"ข้อมูลเดิม | Open-Meteo":"Cached | Open-Meteo"):(th?"อัปเดตแล้ว | Open-Meteo":"Updated | Open-Meteo"));
}

namespace {
void renderDashboard(GfxRenderer& renderer,const calmDashboard::Preferences& p,bool preview){
  using namespace calmDashboard;
  renderer.clearScreen();
  const Rect area=UITheme::getInstance().getContentArea(renderer);
  const int pad=12,x=area.x+pad,width=area.width-2*pad;
  const int line=renderer.getLineHeight(UI_10_FONT_ID), body=renderer.getLineHeight(UI_12_FONT_ID);
  const int bottom=area.y+area.height-pad-line-4;
  const int top=area.y+pad;
  // Calm preset: centered clock and a compact, unframed status row.
  if(p.valid()&&(p.mask&~(calmDashboard::Clock|calmDashboard::Date|calmDashboard::Battery|calmDashboard::Weather))==0){
    const auto now=utcNow();tm local{};
    const bool valid=now>=MIN_DATE&&localtime_r(&now,&local);
    char stamp[96];std::string detail;
    const int clockHeight=std::min(150,std::max(body,area.height/4));
    const int center=area.y+area.height/2;
    int y=center-(p.has(Clock)?clockHeight/2+line:line);
    if(p.has(Clock)){
      if(valid)strftime(stamp,sizeof(stamp),SETTINGS.clockFormat==1?"%I:%M %p":"%H:%M",&local);
      else snprintf(stamp,sizeof(stamp),"--:--");
      renderLargeClock(renderer,stamp,x,y,width,clockHeight);y+=clockHeight+12;
    }
    if(p.has(Date)){
      if(valid)snprintf(stamp,sizeof(stamp),"%02d/%02d/%d %s",local.tm_mday,local.tm_mon+1,local.tm_year+1900+(p.buddhist?543:0),p.buddhist?"BE":"CE");
      else snprintf(stamp,sizeof(stamp),"%s",tr(STR_POCKET_SET_CLOCK));
      drawLine(renderer,UI_12_FONT_ID,x,y,width,stamp);y+=body+18;
    }
    if(p.has(calmDashboard::Weather))detail=weatherLine();
    if(p.has(Battery)){
      uint16_t battery=0;if(!detail.empty())detail+="  |  ";
      if(powerManager.readBatteryPercentage(battery))snprintf(stamp,sizeof(stamp),"%s %u%%",tr(STR_BATTERY),static_cast<unsigned>(battery));
      else snprintf(stamp,sizeof(stamp),"%s --",tr(STR_BATTERY));
      detail+=stamp;
    }
    if(!detail.empty()&&y+line+12<bottom){
      renderer.drawLine(x+width/5,y,x+width*4/5,y,true);y+=12;
      drawLine(renderer,UI_10_FONT_ID,x,y,width,detail);
    }
    if(preview)drawLine(renderer,UI_10_FONT_ID,x,bottom+4,width,tr(STR_CALM_PREVIEW_BACK));
    if(p.dark!=display.isInverted())renderer.invertScreen();
    return;
  }
  Layout layout;
  if(!layout.make(p,top,bottom-top,line)){
    renderer.drawCenteredText(UI_12_FONT_ID,top,tr(STR_SMART_DASHBOARD));
    renderer.drawCenteredText(UI_10_FONT_ID,top+body+8,tr(STR_CALM_SMALL_SCREEN));
    if(p.dark!=display.isInverted())renderer.invertScreen();
    return;
  }
  const time_t now=utcNow();tm local{};
  const bool valid=now>=MIN_DATE&&localtime_r(&now,&local);
  char buf[160];
  auto frame=[&](Group group){
    const auto slot=layout.slots[group];
    if(slot.height>0&&slot.y>top)renderer.drawLine(x+8,slot.y-3,x+width-8,slot.y-3,true);
    return slot;
  };
  auto cardLine=[&](const Slot& slot,int& y,int font,const std::string& text){
    const int lh=renderer.getLineHeight(font);
    if(y+lh<=slot.y+slot.height-3){drawLine(renderer,font,x+8,y,width-16,text);y+=lh+2;return true;}
    return false;
  };
  if(const auto slot=frame(Header);slot.height){
    int y=slot.y+5;
    const bool big=p.has(Clock)&&slot.height>=renderer.getLineHeight(NOTOSANS_18_FONT_ID)+line+10;
    if(p.has(Clock)){
      if(valid){if(SETTINGS.clockFormat==1)strftime(buf,sizeof(buf),"%I:%M %p",&local);else strftime(buf,sizeof(buf),"%H:%M",&local);}
      else snprintf(buf,sizeof(buf),"--:--");
      if(big){const int clockHeight=std::min(100,slot.height-line-14);renderLargeClock(renderer,buf,x+8,y,width-16,clockHeight);y+=clockHeight+4;}
      else cardLine(slot,y,UI_12_FONT_ID,buf);
    }
    std::string details;
    if(p.has(Date)){
      if(valid){snprintf(buf,sizeof(buf),"%02d/%02d/%d %s",local.tm_mday,local.tm_mon+1,local.tm_year+1900+(p.buddhist?543:0),p.buddhist?"BE":"CE");details=buf;}
      else details=tr(STR_POCKET_SET_CLOCK);
    }
    if(p.has(Battery)){
      uint16_t battery=0;
      if(powerManager.readBatteryPercentage(battery))snprintf(buf,sizeof(buf),"%s %u%%",tr(STR_BATTERY),static_cast<unsigned>(battery));
      else snprintf(buf,sizeof(buf),"%s --",tr(STR_BATTERY));
      if(!details.empty())details+=" | ";details+=buf;
    }
    if(!details.empty())cardLine(slot,y,UI_10_FONT_ID,details);
  }
  if(const auto slot=frame(calmDashboard::Forecast);slot.height){
    int y=slot.y+5;
    cardLine(slot,y,UI_10_FONT_ID,weatherLine());
    Location loc;CachedWeather w;
    if(location(loc)&&cached(loc,w)){
      for(int day=0;day<std::min(3,w.count);++day){
        const auto& d=w.days[day];snprintf(buf,sizeof(buf),"%s  %.0f/%.0f C  %d%%",d.date.c_str()+5,d.high,d.low,d.rain);
        if(!cardLine(slot,y,UI_10_FONT_ID,buf))break;
      }
    }
  }
  if(const auto slot=frame(BookCover);slot.height){
    const auto& books=RECENT_BOOKS.getBooks();
    if(books.empty()){int y=slot.y+5;cardLine(slot,y,UI_10_FONT_ID,tr(STR_NO_OPEN_BOOK));}
    else{
      const auto& book=books.front();
      const int coverHeight=slot.height-12,coverWidth=std::min(width/3,coverHeight*2/3);
      bool drawn=false;
      if(coverHeight>=24&&coverWidth>=16&&!book.coverBmpPath.empty()){
        for(int size:{226,400,120}){
          HalFile file;
          const auto path=UITheme::getCoverThumbPath(book.coverBmpPath,size);
          if(!Storage.openFileForRead("DASH",path,file))continue;
          Bitmap bitmap(file);
          if(bitmap.parseHeaders()==BmpReaderError::Ok)
            drawn=renderer.drawBitmap(bitmap,x+8,slot.y+6,coverWidth,coverHeight);
          file.close();if(drawn)break;
        }
      }
      const int tx=drawn?x+coverWidth+20:x+8,tw=x+width-8-tx;
      int yy=slot.y+6;
      const int n=std::max(0,(slot.height-12-line)/(body+2));
      if(n>0)for(const auto& l:renderer.wrappedText(UI_12_FONT_ID,book.title.c_str(),tw,std::min(3,n))){
        renderer.drawText(UI_12_FONT_ID,tx,yy,l.c_str());yy+=body+2;
      }
      const int percent=loadBookProgress(book.path);
      if(percent>=0&&yy+line<=slot.y+slot.height-3){snprintf(buf,sizeof(buf),"%d%%",percent);renderer.drawText(UI_10_FONT_ID,tx,yy,buf);}
    }
  }
  if(const auto slot=frame(Scripture);slot.height){
    int y=slot.y+5;DailyVerseSource source;source.loadDaily();
    cardLine(slot,y,UI_10_FONT_ID,source.reference().empty()?tr(STR_DAILY_VERSE):source.reference());
    const int end=slot.y+slot.height-4;
    const int remain=std::max(0,end-y);
    auto drawBody=[&](int font,const std::string& text,int maxY){
      const int lh=renderer.getLineHeight(font)+2;
      const int n=std::max(0,(maxY-y)/std::max(1,lh));
      if(!n||text.empty())return;
      for(const auto& l:renderer.wrappedText(font,text.c_str(),width-18,n)){
        if(y+lh>maxY)break;
        renderer.drawText(font,x+9,y,l.c_str());y+=lh;
      }
    };
    const bool bilingual=!source.thai().empty()&&!source.english().empty();
    const int thaiEnd=bilingual&&remain>=body+line+4?y+remain/2:end;
    drawBody(UI_12_FONT_ID,source.thai(),thaiEnd);
    drawBody(UI_10_FONT_ID,source.english(),end);
  }
  if(const auto slot=frame(ReadingGoal);slot.height){
    int y=slot.y+5;
    const auto stat=readingSessionLog::recentSummary(now);const int goal=dailyGoal();
    if(valid)snprintf(buf,sizeof(buf),"%s: %lu/%d min%s",tr(STR_READING_GOAL),(unsigned long)(stat.todaySeconds/60),goal,stat.partial?" *":"");
    else snprintf(buf,sizeof(buf),"%s",tr(STR_POCKET_SET_CLOCK));
    cardLine(slot,y,UI_10_FONT_ID,buf);
    if(valid){
      snprintf(buf,sizeof(buf),"%s: %u",tr(STR_READING_STREAK_RECENT),stat.streakDays);cardLine(slot,y,UI_10_FONT_ID,buf);
      if(y+8<=slot.y+slot.height-4){
        const int bw=width-24;renderer.drawRect(x+12,y,bw,8);
        const int fill=std::min(bw-2,static_cast<int>((uint64_t(stat.todaySeconds)*(bw-2))/(goal*60)));
        if(fill>0)renderer.fillRect(x+13,y+1,fill,6,true);
      }
    }
  }
  if(const auto slot=frame(Month);slot.height){
    int y=slot.y+5;
    if(!valid)cardLine(slot,y,UI_10_FONT_ID,tr(STR_POCKET_SET_CLOCK));
    else{
      snprintf(buf,sizeof(buf),"%s  %02d/%d",tr(STR_POCKET_CALENDAR),local.tm_mon+1,local.tm_year+1900+(p.buddhist?543:0));
      cardLine(slot,y,UI_10_FONT_ID,buf);
      const int cell=std::min((width-16)/7,(slot.y+slot.height-4-y)/7);
      if(cell>=line){
        const int start=x+(width-7*cell)/2;
        const char* days[]={"Su","Mo","Tu","We","Th","Fr","Sa"};
        for(int j=0;j<7;++j)drawLine(renderer,UI_10_FONT_ID,start+j*cell,y,cell,days[j]);
        y+=cell;
        for(int day=1;day<=pocket::daysInMonth(local.tm_year+1900,local.tm_mon+1);++day){
          const int pos=pocket::weekday(local.tm_year+1900,local.tm_mon+1,1)+day-1;
          const int xx=start+(pos%7)*cell, yy=y+(pos/7)*cell;
          if(day==local.tm_mday)renderer.drawRect(xx,yy,cell,cell);
          snprintf(buf,sizeof(buf),"%d",day);drawLine(renderer,UI_10_FONT_ID,xx,yy,cell,buf);
        }
      }else{snprintf(buf,sizeof(buf),"%02d / %02d",local.tm_mday,local.tm_mon+1);cardLine(slot,y,UI_12_FONT_ID,buf);}
    }
  }
  if(const auto slot=frame(BiblePlan);slot.height){
    int y=slot.y+5;cardLine(slot,y,UI_10_FONT_ID,tr(STR_BIBLE_PLAN_TRACKER));
    for(int days:biblePlan::lengths){
      const std::string path="/.crosspoint/bible-plan"+std::to_string(days)+"-days.txt";
      std::string raw;biblePlan::Progress progress(days);
      if(Storage.readFileToString("DASH",path,365,raw)&&progress.load(raw))
        snprintf(buf,sizeof(buf),"%d: %d/%d",days,progress.count(),days);
      else snprintf(buf,sizeof(buf),"%d: --",days);
      if(!cardLine(slot,y,UI_10_FONT_ID,buf))break;
    }
  }
  drawLine(renderer,UI_10_FONT_ID,x,bottom+4,width,preview?tr(STR_CALM_PREVIEW_BACK):tr(STR_CALM_SNAPSHOT));
  if(p.dark!=display.isInverted())renderer.invertScreen();
}
} // namespace
void render(GfxRenderer& renderer){renderDashboard(renderer,loadPreferences(),false);}
void renderDailyVerseSleep(GfxRenderer& renderer){
  auto p=loadPreferences();p.mask=calmDashboard::Clock|calmDashboard::Date|calmDashboard::Battery|calmDashboard::Verse;
  renderDashboard(renderer,p,false);
}
void renderPreview(GfxRenderer& renderer,const calmDashboard::Preferences& p){renderDashboard(renderer,p,true);}
} // namespace smartSleep
