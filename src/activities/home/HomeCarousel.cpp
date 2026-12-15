#include "HomeActivity.h"
#include "PocketCompanionActivity.h"
#include "PocketModels.h"
#include "PersonalContentActivity.h"
#include "TarotArt.h"
#include "CompanionMenuUi.h"
#include "HybridArt.h"
#include "BibleNavigationActivity.h"
#include "BibleSearchActivity.h"
#include "BiblePlanActivity.h"
#include "BibleHomeActivity.h"
#include "DictionaryLookupActivity.h"
#include "activities/library/LibraryListActivity.h"
#include "activities/settings/CalmDashboardActivity.h"
#include "activities/settings/PublicReadyActivity.h"
#include "CrossPointSettings.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include <Bitmap.h>
#include <CoverTone.h>
#include <HalStorage.h>
#include <HalClock.h>
#include <HalDisplay.h>
#include <I18n.h>
#include <Memory.h>
#include <algorithm>
#include <cstdio>
#include <ctime>
#include <WiFi.h>
#include "activities/network/WifiSelectionActivity.h"
#include "components/icons/folder.h"
#include "components/icons/library.h"
#include "components/icons/settings2.h"
#include "components/icons/transfer.h"
namespace {
using namespace pocketCarousel;
const char* local(const char* th,const char* en){return I18N.getLanguage()==Language::TH?th:en;}
const char* title(int p){
  const char* names[]={local("กำลังอ่าน","Now reading"),local("เนื้อหาประจำวัน","Daily"),local("วันนี้","Today"),tr(STR_POCKET_WEATHER),tr(STR_POCKET_GAMES),local("เครื่องมือ","Tools"),local("คลังหนังสือ","Library")};
  return names[p];
}
bool dateNow(tm& t){
  time_t now=time(nullptr),rtc;
  if(halClock.utcNow(rtc)&&rtc>=1704067200)now=rtc;
  return now>=1704067200&&localtime_r(&now,&t);
}
}
int HomeActivity::carouselCount()const{
  using namespace pocketCarousel;
  if(carouselState_.chooser)return carouselState_.pageCount();
  if(carouselState_.quick)return 10;
  switch(carouselState_.page){
    case Books:return homeActions(hasContinueReading);
    case LibraryPage:return libraryActions(static_cast<int>(recentBooks.size()));
    case Bible:return contentPack_==personal::Pack::Bible?5:contentPack_==personal::Pack::Quran?5:contentPack_==personal::Pack::Tipitaka?4:3;
    case Calendar:return 5;
    case Weather:return 3;
    case Games:return 3;
    case Tools:return 11+(hasPlugins?1:0)+(hasOpdsServers?1:0);
    default:return 0;
  }
}
const char* HomeActivity::carouselLabel(int row)const{
  using namespace pocketCarousel;
  if(carouselState_.chooser)return title(carouselState_.pageAt(row));
  if(carouselState_.quick){
    const char* labels[]={local("โหมดกลางคืน","Night mode"),local("รีเฟรชจอ","Refresh display"),tr(STR_CAT_READER),tr(STR_FILE_TRANSFER),local("ธีม","Themes"),local("หน้าพักจอ","Screensavers"),local("ชุดเนื้อหา","Content packs"),tr(STR_SETTINGS_TITLE),local("จัดหน้า Carousel","Customize carousel"),local("พักจอเป็นปกหนังสือ","Book cover sleep")};
    return labels[row];
  }
  switch(carouselState_.page){
    case Books:return hasContinueReading&&row==0?tr(STR_CONTINUE_READING):tr(STR_LIBRARY);
    case LibraryPage:{const int n=recentCount(static_cast<int>(recentBooks.size()));const char* l[]={tr(STR_LIBRARY),tr(STR_BROWSE_FILES),local("รายการโปรด","Favorites")};if(row>=n)return l[row-n];const auto& b=recentBooks[row];return b.title.empty()?b.path.c_str():b.title.c_str();}
    case Bible:{if(contentPack_==personal::Pack::Bible){const char* l[]={tr(STR_DAILY_VERSE),local("อ่านพระคัมภีร์เต็ม","Read full Bible"),tr(STR_VERSE_RANDOM),local("สุ่มอัตโนมัติ","Auto verse"),local("เปลี่ยนชุดเนื้อหา","Change content pack")};return l[row];}row=dailyAction(row,carouselCount(),contentPack_==personal::Pack::Bible);if(row<0)return "";if(row==carouselCount()-1)return local("เปลี่ยนชุดเนื้อหา","Change content pack");if(contentPack_!=personal::Pack::Bible){if(row==2)return contentPack_==personal::Pack::Quran?local("คำแปลไทย (EPUB)","Thai translation (EPUB)"):local("คลังบาลี (ไฟล์ EPUB)","Pali library (EPUB files)");if(row==3)return local("คำแปลอังกฤษ (EPUB)","English translation (EPUB)");return row==0?local("เนื้อหาวันนี้","Daily reading"):local("เปิดคลังเนื้อหา","Browse content");}const char* l[]={local("อ่านพระคัมภีร์ต่อ","Continue scripture"),tr(STR_BIBLE_OLD),tr(STR_BIBLE_NEW),tr(STR_DAILY_VERSE),tr(STR_BIBLE_SEARCH),tr(STR_BIBLE_SAVED),tr(STR_BIBLE_PLAN_TRACKER)};return l[row];}
    case Calendar:{const char* l[]={local("ปฏิทินรายเดือน","Monthly calendar"),local("พยากรณ์ 7 วัน","7-day forecast"),local("อัปเดตพยากรณ์","Update forecast"),tr(STR_POCKET_LOCATION),local("รูปแบบปี","Calendar era")};return l[row];}
    case Weather:{const char* l[]={local("พยากรณ์เต็ม","Full forecast"),tr(STR_POCKET_LOCATION),local("อัปเดตพยากรณ์","Update forecast")};return l[row];}
    case Games:{const char* l[]={"Sudoku","Blackjack","Tic Tac Toe"};return l[row];}
    case Tools:{const char* l[]={local("ชุดเนื้อหา","Content packs"),local("หน้าพักจอ","Screensavers"),local("ธีม","Themes"),local("โอนไฟล์","Transfer"),local("ตั้งค่าระบบ","System"),local("ตั้งค่าด่วน","Quick settings"),local("พจนานุกรม","Dictionary"),local("สถิติการอ่าน","Reading stats"),local("ปรับแต่ง","Personalize"),local("ช่วยเหลือ","Support"),local("จัดหน้า Carousel","Customize carousel")};if(row<11)return l[row];return row==11&&hasPlugins?tr(STR_PLUGINS):tr(STR_OPDS_BROWSER);}
    default:return "";
  }
}
void HomeActivity::refreshCarouselPrefs(){
  // A pack can alter global geometry or disable the carousel. Recreate Home
  // rather than reuse a layout constructed for a different theme.
  activityManager.goHome();
}
void HomeActivity::updateCarouselWeather(){
  auto fetch=[this](bool connected,bool owned){
    bool ok=false;
    if(connected){
      {RenderLock lock;weatherNotice_=local("กำลังอัปเดต","Updating forecast");}
      requestUpdateAndWait();
      {RenderLock lock;ok=smartSleep::refreshWeather();}
    }
    if(owned){WiFi.disconnect();WiFi.mode(WIFI_OFF);}
    {RenderLock lock;weatherNotice_=ok?local("อัปเดตแล้ว","Forecast updated"):local("อัปเดตไม่สำเร็จ ใช้ข้อมูลเดิม","Update unavailable; cached data retained");}
    requestUpdate();
  };
  if(WiFi.status()==WL_CONNECTED){fetch(true,false);return;}
  if(auto a=makeUniqueNoThrow<WifiSelectionActivity>(renderer,mappedInput,true))
    startActivityForResult(std::move(a),[fetch](const ActivityResult& result){const auto* wifi=std::get_if<WifiResult>(&result.data);fetch(!result.isCancelled&&wifi&&wifi->connected,true);});
}
void HomeActivity::activateCarousel(int row){
  using namespace pocketCarousel;
  auto pocket=[this](int n){if(auto a=makeUniqueNoThrow<PocketCompanionActivity>(renderer,mappedInput,n))startActivityForResult(std::move(a),nullptr);};
  auto theme=[this](){if(auto a=makeUniqueNoThrow<CalmDashboardActivity>(renderer,mappedInput))startActivityForResult(std::move(a),[this](const ActivityResult&){refreshCarouselPrefs();});};
  auto direct=[this](CalmDashboardActivity::Entry entry){
    if(auto a=makeUniqueNoThrow<CalmDashboardActivity>(renderer,mappedInput,entry))
      startActivityForResult(std::move(a),[this,entry](const ActivityResult&){
        if(entry==CalmDashboardActivity::Entry::Themes){refreshCarouselPrefs();return;}
        RenderLock lock;
        const auto p=smartSleep::loadPreferences();
        contentPack_=p.contentPack;carouselState_.daily=p.dailyVisible&&contentPack_!=personal::Pack::None;
        carouselState_.today=p.today;carouselState_.games=p.games;carouselState_.order=p.pageOrder;carouselState_.normalize();
        if(entry==CalmDashboardActivity::Entry::Content){carouselState_.selected[Bible]=0;verseReady_=false;dailyLabel_.clear();dailyText_.clear();dailyId_.clear();}
        requestUpdate();
      });
  };
  if(carouselState_.chooser){
    {RenderLock lock;carouselState_.choosePage();}requestUpdate();return;
  }
  if(carouselState_.quick){
    switch(row){
      case 0:if(SETTINGS.slideSwitchAction!=CrossPointSettings::SLIDE_SWITCH_NIGHT_MODE){SETTINGS.screenInverted=!SETTINGS.screenInverted;SETTINGS.saveToFile();}requestUpdate();return;
      case 1:{RenderLock lock;forceCarouselRefresh_=true;}requestUpdate();return;
      case 2:activityManager.goToSettings(SettingsSection::Reader);return;
      case 3:onFileTransferOpen();return;
      case 4:direct(CalmDashboardActivity::Entry::Themes);return;
      case 5:direct(CalmDashboardActivity::Entry::Screensavers);return;
      case 6:direct(CalmDashboardActivity::Entry::Content);return;
      case 7:onSettingsOpen();return;
      case 8:direct(CalmDashboardActivity::Entry::Carousel);return;
      case 9:{
        RenderLock lock;auto p=smartSleep::loadPreferences();p.sleepStyle=personal::SleepStyle::Cover;p.shuffleSleep=false;
        const auto oldPrefs=smartSleep::loadPreferences();
        const auto oldScreen=SETTINGS.sleepScreen;
        if(smartSleep::savePreferences(p)){
          SETTINGS.sleepScreen=CrossPointSettings::SMART_DASHBOARD;
          if(SETTINGS.saveToFile())quickNotice_=local("พักจอเป็นปกหนังสือแล้ว","Book cover sleep enabled");
          else{SETTINGS.sleepScreen=oldScreen;smartSleep::savePreferences(oldPrefs);quickNotice_=tr(STR_POCKET_SAVE_ERROR);}
        }else quickNotice_=tr(STR_POCKET_SAVE_ERROR);
        requestUpdate();return;
      }
    }
  }
  switch(carouselState_.page){
    case Books:
      if(row==0&&hasContinueReading&&!recentBooks.empty())onRecentBookSelected(recentBooks.front().path);
      else {RenderLock lock;carouselState_.page=LibraryPage;carouselState_.selected[LibraryPage]=recentCount(static_cast<int>(recentBooks.size()));requestUpdate();}
      return;
    case LibraryPage:{
      const int n=recentCount(static_cast<int>(recentBooks.size()));
      if(row<n)onRecentBookSelected(recentBooks[row].path);
      else if(row==n)onLibraryOpen();
      else if(row==n+1)onFileBrowserOpen();
      else if(row==n+2){if(auto a=makeUniqueNoThrow<LibraryListActivity>(renderer,mappedInput,true))activityManager.replaceActivity(std::move(a));}
      return;
    }
    case Bible:
      if(contentPack_==personal::Pack::Bible){
        if(row==0)activityManager.goToDailyVerse();
        else if(row==1)activityManager.goToBible();
        else if(row==2||row==3){RenderLock lock;carouselVerse_.loadDaily();verseReady_=true;verseSaveFailed_=row==2?!carouselVerse_.randomize():!carouselVerse_.cycleMode();requestUpdate();}
        else if(row==4)direct(CalmDashboardActivity::Entry::Content);
        return;
      }
      row=dailyAction(row,carouselCount(),contentPack_==personal::Pack::Bible);if(row<0)return;
      if(row==carouselCount()-1){direct(CalmDashboardActivity::Entry::Content);return;}
      if(contentPack_!=personal::Pack::Bible){
        if(row>=2){
          if(contentPack_==personal::Pack::Quran){const char* path=row==2?"/content/quran/library/quran-th.epub":"/content/quran/library/quran-en.epub";if(Storage.exists(path)){onSelectBook(path);return;}}
          const char* folder=contentPack_==personal::Pack::Quran?"/content/quran/library":"/content/tipitaka/library";
          if(Storage.exists(folder)){if(auto a=makeUniqueNoThrow<FileBrowserActivity>(renderer,mappedInput,folder))activityManager.replaceActivity(std::move(a));return;}
          onFileBrowserOpen();return;
        }
        if(auto a=makeUniqueNoThrow<PersonalContentActivity>(renderer,mappedInput,contentPack_,row==0))startActivityForResult(std::move(a),nullptr);return;
      }
      return;
    case Calendar:
      if(row==0)pocket(1);
      else if(row==1)pocket(2);
      else if(row==2)updateCarouselWeather();
      else if(row==3)pocket(8);
      else{RenderLock lock;auto prefs=smartSleep::loadPreferences();if(dualEra_){prefs.dualEra=false;prefs.buddhist=false;}else if(!calendarBE_)prefs.buddhist=true;else prefs.dualEra=true;if(smartSleep::savePreferences(prefs)){dualEra_=prefs.dualEra;calendarBE_=prefs.buddhist;}requestUpdate();}
      return;
    case Weather:if(row==0)pocket(2);else if(row==1)pocket(8);else updateCarouselWeather();return;
    case Games:pocket(row==0?7:row==1?6:5);return;
    case Tools:
      switch(row){
        case 0:direct(CalmDashboardActivity::Entry::Content);return;
        case 1:direct(CalmDashboardActivity::Entry::Screensavers);return;
        case 2:direct(CalmDashboardActivity::Entry::Themes);return;
        case 3:onFileTransferOpen();return;
        case 4:onSettingsOpen();return;
        case 5:{RenderLock lock;quickNotice_.clear();carouselState_.openQuick();}requestUpdate();return;
        case 6:if(auto a=makeUniqueNoThrow<DictionaryLookupActivity>(renderer,mappedInput))startActivityForResult(std::move(a),nullptr);return;
        case 7:pocket(3);return;
        case 8:theme();return;
        case 9:if(auto a=makeUniqueNoThrow<PublicReadyActivity>(renderer,mappedInput))startActivityForResult(std::move(a),[this](const ActivityResult&){refreshCarouselPrefs();});return;
        case 10:direct(CalmDashboardActivity::Entry::Carousel);return;
        default:if(row==11&&hasPlugins)onPluginsOpen();else onOpdsBrowserOpen();return;
      }
  }
}
void HomeActivity::loopCarousel(){
  using B=MappedInputManager::Button;using namespace pocketCarousel;
  if(bookOption_>=0){loopBookOptions();return;}
  // Keep long press handling isolated from readers and subactivities.
  if(mappedInput.wasLongPressed(B::Back,700)){
    {RenderLock lock;if(carouselState_.quick)carouselState_.back();else{quickNotice_.clear();carouselState_.openQuick();}}
    requestUpdate();return;
  }
  if(!carouselState_.quick&&!carouselState_.chooser&&mappedInput.wasLongPressed(B::Down,700)){
    {RenderLock lock;carouselState_.openChooser();}requestUpdate();return;
  }
  if(!carouselState_.quick&&!carouselState_.chooser&&mappedInput.wasLongPressed(B::Up,700)){
    {RenderLock lock;carouselState_.back();carouselState_.page=Books;carouselState_.selected[Books]=0;}requestUpdate();return;
  }
  if(mappedInput.wasLongPressed(B::Confirm,700)){
    const int row=carouselState_.row(carouselCount());
    if(!carouselState_.chooser&&!carouselState_.quick&&((carouselState_.page==LibraryPage&&row<recentCount(static_cast<int>(recentBooks.size())))||(carouselState_.page==Books&&row==0&&hasContinueReading))){
      RenderLock lock;bookOption_=carouselState_.page==Books?0:row;bookOptionRow_=0;
      bookFavorite_=false;bookOptionFailed_=!LibraryListActivity::favoriteState(recentBooks[bookOption_].path,bookFavorite_);
      requestUpdate();
    }else if(!carouselState_.chooser&&!carouselState_.quick&&hasContinueReading&&!recentBooks.empty())onRecentBookSelected(recentBooks.front().path);
    else activateCarousel(carouselState_.row(carouselCount()));
    return;
  }
  if(mappedInput.wasReleased(B::Back)){
    {RenderLock lock;carouselState_.back();}requestUpdate();return;
  }
  if(mappedInput.wasReleased(B::Confirm)){activateCarousel(carouselState_.row(carouselCount()));return;}
  RenderLock lock;
  if(mappedInput.wasReleased(B::Up)||mappedInput.wasReleased(B::Down)){
    carouselState_.direction(true,mappedInput.wasReleased(B::Up)?-1:1,carouselCount());
  }else if(mappedInput.wasReleased(B::Left)||mappedInput.wasReleased(B::Right)){
    carouselState_.direction(false,mappedInput.wasReleased(B::Left)?-1:1,carouselCount());
  }else return;
  if(carouselState_.page==Bible&&contentPack_==personal::Pack::Bible&&(!verseReady_||carouselVerse_.loadedDay()!=DailyVerseSource::dayKey())){carouselVerse_.loadDaily();verseReady_=true;}
  requestUpdate();
}
// The renderer only scales down; center the real decoded dimensions rather
// than the nominal slot. Never upscale a tiny thumbnail.
bool HomeActivity::drawCarouselCover(const RecentBook& book,int x,int y,int width,int height,bool large){
  if(book.coverBmpPath.empty()||width<=0||height<=0)return false;
  const int bigSizes[]={coverTone::detailedThumbHeight,480,400,226,176,120};
  const int smallSizes[]={176,226,120,coverTone::detailedThumbHeight,400,480};
  for(int i=0;i<6;++i){
    const int size=large?bigSizes[i]:smallSizes[i];
    HalFile f;const auto path=UITheme::getCoverThumbPath(book.coverBmpPath,size);
    if(!Storage.openFileForRead("HOME",path.c_str(),f))continue;
    Bitmap bm(f);bool drawn=false;
    if(bm.parseHeaders()==BmpReaderError::Ok&&bm.getWidth()>0&&bm.getHeight()>0)
      drawn=renderer.drawBookCover(bm,x,y,width,height);
    f.close();if(drawn)return true;
  }
  return false;
}
void HomeActivity::renderCarousel(){
  if(bookOption_>=0){renderBookOptions();return;}
  using namespace pocketCarousel;
  using Icon=companionMenu::Icon;
  renderer.clearScreen();
  const auto& m=UITheme::getInstance().getMetrics();
  const auto safe=UITheme::getInstance().getScreenSafeArea(renderer,true);
  const int x=safe.x+12,width=safe.width-24,small=renderer.getLineHeight(UI_10_FONT_ID),lh=renderer.getLineHeight(UI_12_FONT_ID);
  const int footer=safe.y+safe.height-small-8;
  const int top=safe.y+m.topPadding+m.headerHeight+6,bottom=footer-small-18;
  int y=top;
  const int count=carouselCount(),sel=carouselState_.row(count);
  const auto p=carouselState_.page;
  const bool chooser=carouselState_.chooser;
  const bool quick=carouselState_.quick||chooser;
  using Style=calmDashboard::CarouselStyle;
  const bool unified=SETTINGS.uiTheme==CrossPointSettings::NONGJOB;
  const bool soft=!unified&&carouselStyle_==Style::Soft,pixel=carouselStyle_==Style::Pixel,inkStyle=carouselStyle_==Style::Ink;
  const bool editorial=carouselStyle_==Style::Editorial;
  const bool cards=false;
  GUI.drawHeader(renderer,UITheme::getInstance().getHeaderRect(renderer,true),chooser?local("เลือกหน้า","Jump to page"):quick?local("ตั้งค่าด่วน","Quick settings"):p==Bible?personal::packName(contentPack_):title(p),nullptr,false);
  auto centered=[&](const char* s,int font=UI_10_FONT_ID){
    const int h=renderer.getLineHeight(font);
    if(y+h<=bottom)UITheme::drawCenteredWrappedText(renderer,Rect{x,y,width,h},font,s,1);
    y+=h+5;
  };
  const bool biblePage=!quick&&p==Bible&&contentPack_==personal::Pack::Bible;
  const int minRow=(biblePage||(!quick&&p==Books))?std::max(30,lh+6):std::max(40,lh+12);
  if(editorial&&!quick&&bottom-y>count*minRow+lh+18){
    renderer.drawLine(x,y,x+width,y,2,true);y+=9;
  }
  int firstAction=0;
  if(!quick&&p==Books&&!recentBooks.empty()){
    auto& book=recentBooks.front();
    const auto layout=CoverLayout::make(width,bottom-y,lh,small,minRow);
    if(layout.coverHeight>=70){
      const int h=layout.coverHeight,cw=layout.coverWidth,cx=x+(width-cw)/2;
      if(!largeCoverReady_){
        bool loading=false;Rect popup{};
        const auto oldPath=book.coverBmpPath;
        loadGridCover(book,coverTone::detailedThumbHeight,loading,popup);
        if(book.coverBmpPath.empty())book.coverBmpPath=oldPath;
        largeCoverReady_=true;
        if(loading){requestUpdate();return;}
      }
      if(!drawCarouselCover(book,cx,y,cw,h,true)){
        renderer.drawRect(cx,y,cw,h);companionMenu::icon(renderer,Icon::Book,cx+(cw-32)/2,y+(h-32)/2);
      }
      y+=h+8;
    }
    const auto& bookTitle=book.title.empty()?book.path:book.title;
    for(const auto& line:renderer.wrappedText(UI_12_FONT_ID,bookTitle.c_str(),width,2))centered(line.c_str(),UI_12_FONT_ID);
    if(!book.author.empty())centered(renderer.truncatedText(UI_10_FONT_ID,book.author.c_str(),width).c_str());
    if(continueReadingProgress>=0&&bottom-y>=count*minRow+small+12){
      const int progress=std::clamp(continueReadingProgress,0,100),bar=width-100;
      if(bar>0){renderer.drawRect(x+12,y+4,bar,5);if(progress>0)renderer.fillRect(x+13,y+5,(bar-2)*progress/100,3,true);
        const auto text=std::to_string(progress)+"%";renderer.drawText(UI_10_FONT_ID,x+bar+22,y,text.c_str());y+=small+5;}
    }
    y=std::max(top,bottom-2*minRow);
  }else if(!quick&&p==Books){
    if(bottom-y>minRow+90){
      companionMenu::icon(renderer,Icon::Book,x+(width-32)/2,y+12);y+=54;
      centered(local("ยังไม่มีหนังสือที่กำลังอ่าน","No current book"),UI_12_FONT_ID);
    }
    y=std::max(y,bottom-minRow);
  }else if(!quick&&p==LibraryPage){
    const int n=recentCount(static_cast<int>(recentBooks.size()));
    if(n>0&&bottom-y>small+5)centered(local("อ่านล่าสุด","RECENTLY READ"));
    const auto shelf=ShelfLayout::make(width,bottom-y,n,small,minRow);
    if(shelf.columns>0){
      if(!shelfCoversReady_){
        bool loading=false;Rect popup{};
        for(int i=0;i<n;++i){
          auto& book=recentBooks[i];const auto oldPath=book.coverBmpPath;
          // Reuse a large existing cover for the first book when available.
          if(!oldPath.empty()&&(Storage.exists(UITheme::getCoverThumbPath(oldPath,coverTone::detailedThumbHeight).c_str())||Storage.exists(UITheme::getCoverThumbPath(oldPath,480).c_str())))continue;
          loadGridCover(book,176,loading,popup);
          if(book.coverBmpPath.empty())book.coverBmpPath=oldPath;
        }
        shelfCoversReady_=true;
        if(loading){requestUpdate();return;}
      }
      for(int i=0;i<n;++i){
        const int xx=x+(i%2)*(shelf.cellWidth+12),yy=y+(i/2)*shelf.cellHeight;
        const auto& book=recentBooks[i];
        const int cw=std::min(shelf.cellWidth-12,shelf.coverHeight*2/3),cx=xx+(shelf.cellWidth-cw)/2;
        if(i==sel)renderer.drawRoundedRect(xx,yy,shelf.cellWidth,shelf.cellHeight-2,2,4,true);
        if(!drawCarouselCover(book,cx,yy+3,cw,shelf.coverHeight,false)){
          renderer.drawRect(cx,yy+3,cw,shelf.coverHeight);companionMenu::icon(renderer,Icon::Book,cx+(cw-32)/2,yy+3+(shelf.coverHeight-32)/2);
        }
        const auto& label=book.title.empty()?book.path:book.title;
        UITheme::drawCenteredWrappedText(renderer,Rect{xx+4,yy+shelf.coverHeight+6,shelf.cellWidth-8,small},UI_10_FONT_ID,label.c_str(),1);
      }
      y+=shelf.rows*shelf.cellHeight+6;firstAction=n;
    }
  }else if(!quick&&p==Bible&&contentPack_!=personal::Pack::Bible){
    if(bottom-y>count*minRow+3*lh+48){
      centered(personal::packName(contentPack_),UI_12_FONT_ID);
      if(!verseReady_){verseReady_=true;personal::daily(contentPack_,dailyLabel_,dailyText_,&dailyId_);}
      if(contentPack_==personal::Pack::Tarot&&bottom-y-count*minRow>120&&tarotArt::draw(renderer,dailyId_,x,y,width,100))y+=108;
      else{companionMenu::icon(renderer,contentPack_==personal::Pack::Tarot?Icon::Cards:Icon::Book,x+(width-32)/2,y+5);y+=48;}
      const auto path=std::string("/content/")+personal::packFolder(contentPack_)+"/index.txt";
      if(!dailyLabel_.empty()&&!dailyText_.empty()){
        centered(dailyLabel_.c_str(),UI_12_FONT_ID);
        const int n=std::max(0,std::min(4,(bottom-y-count*minRow)/(lh+5)));
        if(n)for(const auto& line:renderer.wrappedText(UI_12_FONT_ID,dailyText_.c_str(),width-12,n))centered(line.c_str(),UI_12_FONT_ID);
      }else centered(Storage.exists(path.c_str())?local("ตรวจสอบชุดข้อมูล","Check content files"):local("ติดตั้งชุดข้อมูลบน SD Card","Install content on SD Card"));
    }
  }else if(!quick&&p==Bible){
    if(!verseReady_||carouselVerse_.loadedDay()!=DailyVerseSource::dayKey()){carouselVerse_.loadDaily();verseReady_=true;}
    centered(verseSaveFailed_?tr(STR_POCKET_SAVE_ERROR):tr(STR_DAILY_VERSE));
    centered(carouselVerse_.reference().c_str(),UI_12_FONT_ID);
    const int n=dailyVerse::previewLines(bottom-y,lh+5,minRow,count);
    if(n>0){
      auto preview=[&](const std::string& text,const char* missing){
        const auto lines=renderer.wrappedText(UI_12_FONT_ID,text.empty()?missing:text.c_str(),width-14,n);
        for(const auto& line:lines)centered(line.c_str(),UI_12_FONT_ID);
      };
      preview(carouselVerse_.thai(),local("ไม่มีคำแปลไทย","Thai unavailable"));
      if(bottom-y>count*minRow+lh+8){renderer.drawLine(x+width/3,y,x+2*width/3,y,true);y+=8;}
      preview(carouselVerse_.english(),local("ไม่มีคำแปลอังกฤษ","English unavailable"));
    }
    y=std::max(y,bottom-count*minRow);
  }else if(!quick&&p==Calendar){
    tm today{};char buf[112];
    if(dateNow(today)){
      const bool th=I18N.getLanguage()==Language::TH;
      const char* days[]={"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};
      const char* thai[]={"วันอาทิตย์","วันจันทร์","วันอังคาร","วันพุธ","วันพฤหัสบดี","วันศุกร์","วันเสาร์"};
      if(bottom-y-count*minRow>3*lh+78){
        snprintf(buf,sizeof(buf),"%02d",today.tm_mday);
        if(width>=210){const int art=72;smartSleep::renderLargeClock(renderer,buf,x,y,width-art-10,68);hybridArt::draw(renderer,0,x+width-art,y,art);y+=76;}
        else{smartSleep::renderLargeClock(renderer,buf,x,y,width,60);y+=64;}
      }
      centered(th?thai[today.tm_wday]:days[today.tm_wday],UI_12_FONT_ID);
      if(dualEra_)snprintf(buf,sizeof(buf),"%02d/%02d/%d | %d BE",today.tm_mday,today.tm_mon+1,today.tm_year+1900,today.tm_year+2443);
      else snprintf(buf,sizeof(buf),"%02d/%02d/%d %s",today.tm_mday,today.tm_mon+1,today.tm_year+1900+(calendarBE_?543:0),calendarBE_?"BE":"CE");
      centered(buf);
      personal::Lunar lunar;
      if(personal::loadLunar(today.tm_year+1900,today.tm_mon+1,today.tm_mday,lunar)){
        if(lunar.month==88){
          if(th)snprintf(buf,sizeof(buf),"%s %d ค่ำ เดือน 8 หลัง%s",lunar.waxing?"ขึ้น":"แรม",lunar.day,lunar.holy?" | วันพระ":"");
          else snprintf(buf,sizeof(buf),"%s %d, second month 8%s",lunar.waxing?"Waxing":"Waning",lunar.day,lunar.holy?" | Uposatha":"");
        }else if(th)snprintf(buf,sizeof(buf),"%s %d ค่ำ เดือน %d%s",lunar.waxing?"ขึ้น":"แรม",lunar.day,lunar.month,lunar.holy?" | วันพระ":"");
        else snprintf(buf,sizeof(buf),"%s %d, lunar month %d%s",lunar.waxing?"Waxing":"Waning",lunar.day,lunar.month,lunar.holy?" | Uposatha":"");
        centered(buf);
      }else centered(local("ยังไม่มีข้อมูลจันทรคติไทย","Thai lunar data not installed"));
      const int cell=std::min((width-12)/7,24);
      if(cell>=small+3&&bottom-y-count*minRow>7*cell+2*lh+16){
        const int gx=x+(width-7*cell)/2;
        const char* weekdays[]={"S","M","T","W","T","F","S"};
        const char* thdays[]={"อา","จ","อ","พ","พฤ","ศ","ส"};
        for(int d=0;d<7;++d)UITheme::drawCenteredWrappedText(renderer,Rect{gx+d*cell,y,cell,cell},UI_10_FONT_ID,th?thdays[d]:weekdays[d],1);
        y+=cell;std::array<personal::Lunar,31> dates;const bool have=personal::loadLunarMonth(today.tm_year+1900,today.tm_mon+1,dates);
        const int start=pocket::weekday(today.tm_year+1900,today.tm_mon+1,1),daysIn=pocket::daysInMonth(today.tm_year+1900,today.tm_mon+1);
        for(int d=1;d<=daysIn;++d){const int pos=start+d-1,xx=gx+pos%7*cell,yy=y+pos/7*cell;const bool active=d==today.tm_mday;
          if(active)renderer.fillRect(xx+1,yy+1,cell-2,cell-2,true);
          snprintf(buf,sizeof(buf),"%d",d);UITheme::drawCenteredWrappedText(renderer,Rect{xx,yy,cell,cell},UI_10_FONT_ID,buf,1,!active);
          if(have&&dates[d-1].holy)renderer.fillRect(xx+cell-4,yy+2,2,2,!active);
        }
        y+=((start+daysIn+6)/7)*cell+6;
      }
    }else centered(tr(STR_POCKET_SET_CLOCK));
    if(bottom-y>count*minRow+small+10){renderer.drawLine(x,y,x+width,y,true);y+=8;centered(smartSleep::cachedWeatherSummary().c_str(),UI_12_FONT_ID);}
    if(!weatherNotice_.empty()&&bottom-y>count*minRow+small+5)centered(weatherNotice_.c_str());
  }else if(!quick&&p==Weather){
    const int end=bottom-count*minRow-8-(weatherNotice_.empty()?0:small+5);
    if(end>y+small*3){smartSleep::renderForecast(renderer,y,end);y=end+5;}
    if(!weatherNotice_.empty())centered(weatherNotice_.c_str());
  }else if(!quick&&p==Games&&bottom-y-count*minRow>small+16){
    if(bottom-y-count*minRow>82){
      companionMenu::icon(renderer,Icon::Game,x+(width-32)/2,y+7);y+=48;
    }
    centered(local("พักสักนิด เล่นสักหน่อย","A little time to play"));y+=8;
  }
  const int actionCount=count-firstAction;
  const auto rows=Rows::make(bottom-y,actionCount,std::max(0,sel-firstAction),!quick&&p==Games?100:62,minRow);
  const int rh=rows.height;
  if(rows.count>0&&rows.count<actionCount){
    const int rail=bottom-y,thumb=std::max(3,rail*rows.count/actionCount);
    renderer.fillRect(x+width+3,y+(rail-thumb)*rows.first/std::max(1,actionCount-rows.count),2,thumb,true);
  }
  auto pageIcon=[&](int pg,int ix,int iy){
    if(pg==Tools)renderer.drawIcon(Settings2Icon,ix,iy,32);
    else if(pg==LibraryPage)renderer.drawIcon(LibraryIcon,ix,iy,32);
    else companionMenu::icon(renderer,pg==Books?Icon::Book:pg==Bible?Icon::Bookmark:pg==Calendar?Icon::Calendar:pg==Weather?Icon::Weather:Icon::Game,ix,iy);
  };
  for(int i=firstAction+rows.first;i<firstAction+rows.first+rows.count;++i,y+=rh){
    const bool active=i==sel;
    const bool glyph=rh>=38&&width>=170;
    const int idx=i;
    const bool primary=!quick&&(p==Books||p==Bible)&&i==0;
    // Keep icon rows unfilled so the existing 1-bit artwork stays legible.
    const bool solid=active&&(!glyph||primary)&&!inkStyle;
    if(solid)renderer.fillRect(x,y+1,width,rh-3,true);
    else if(active||cards){
      if(pixel)renderer.drawRect(x,y+1,width,rh-3,active?2:1,true);
      else if(!inkStyle)renderer.drawRoundedRect(x,y+1,width,rh-3,active?2:1,soft?8:3,true);
    }
    const bool drawGlyph=glyph&&!solid;
    const int ix=x+12,iy=y+(rh-32)/2;
    if(drawGlyph){
      if(chooser)pageIcon(carouselState_.pageAt(i),ix,iy);
      else if(quick){
        constexpr Icon quickIcons[]={Icon::Moon,Icon::Refresh,Icon::Text,Icon::Refresh,Icon::Theme,Icon::Sleep,Icon::Pack,Icon::Help,Icon::Grid,Icon::Book};
        if(i==3)renderer.drawIcon(TransferIcon,ix,iy,32);
        else if(i==7)renderer.drawIcon(Settings2Icon,ix,iy,32);
        else if(i>=0&&i<10)companionMenu::icon(renderer,quickIcons[i],ix,iy);
      }else if(p==Books||p==LibraryPage){
        const int n=recentCount(static_cast<int>(recentBooks.size()));
        if((p==LibraryPage&&idx==n)||(p==Books&&(!hasContinueReading||idx==1)))renderer.drawIcon(LibraryIcon,ix,iy,32);
        else if(p==LibraryPage&&idx==n+1)renderer.drawIcon(FolderIcon,ix,iy,32);
        else companionMenu::icon(renderer,p==LibraryPage&&idx==n+2?Icon::Bookmark:Icon::Book,ix,iy);
      }else if(p==Bible){if(biblePage&&i==2)companionMenu::icon(renderer,Icon::Refresh,ix,iy);else if(biblePage&&i==3)companionMenu::icon(renderer,Icon::Calendar,ix,iy);else{const int action=contentPack_==personal::Pack::Bible?i:dailyAction(i,count,false);if(action==count-1)renderer.drawIcon(Settings2Icon,ix,iy,32);else companionMenu::icon(renderer,contentPack_==personal::Pack::Bible&&action==4?Icon::Search:contentPack_==personal::Pack::Bible&&action==5?Icon::Bookmark:contentPack_==personal::Pack::Bible&&action==6?Icon::Calendar:Icon::Book,ix,iy);}}
      else if(p==Calendar)companionMenu::icon(renderer,i==0?Icon::Calendar:i==3?Icon::Location:Icon::Weather,ix,iy);
      else if(p==Weather)companionMenu::icon(renderer,i==1?Icon::Location:Icon::Weather,ix,iy);
      else if(p==Games)companionMenu::icon(renderer,i==0?Icon::Grid:i==1?Icon::Cards:Icon::Game,ix,iy);
      else if(p==Tools){
        if(i==3)renderer.drawIcon(TransferIcon,ix,iy,32);
        else if(i==4)renderer.drawIcon(Settings2Icon,ix,iy,32);
        else companionMenu::icon(renderer,companionMenu::toolIcon(i),ix,iy);
      }
    }
    const int tx=x+(drawGlyph?55:14);
    std::string text=carouselLabel(i);
    if(biblePage&&i==3){text+=": ";text+=carouselVerse_.modeLabel();}
    if(carouselState_.quick&&i==0)text+=SETTINGS.screenInverted?"  ON":"  OFF";
    if(carouselState_.quick&&i==9&&!quickNotice_.empty())text=quickNotice_;
    if(!quick&&p==Calendar&&i==4)text=dualEra_?"BE + CE":calendarBE_?"BE":"CE";
    const auto label=renderer.truncatedText(UI_12_FONT_ID,text.c_str(),x+width-24-tx);
    renderer.drawText(UI_12_FONT_ID,tx,y+(rh-lh)/2,label.c_str(),!solid,active?EpdFontFamily::BOLD:EpdFontFamily::REGULAR);
    if(active&&!solid&&rh>14)renderer.fillRect(x+3,y+7,pixel?5:3,rh-14,true);
    if(active){const int ax=x+width-12,ay=y+rh/2;renderer.drawLine(ax-4,ay-5,ax+1,ay,!solid);renderer.drawLine(ax+1,ay,ax-4,ay+5,!solid);}
    if(!cards&&!solid&&p!=Books)renderer.drawLine(x+8,y+rh-1,x+width-8,y+rh-1,true);
  }
  // Low-noise page indicator. Only the active page is named.
  const int total=carouselState_.pageCount(),dotY=footer-6;
  const int dotW=8,gap=8,activeW=20,span=total*(dotW+gap)-gap+activeW-dotW;
  int dx=x+(width-span)/2;
  for(int i=0;i<total;++i){
    const bool active=carouselState_.pageAt(i)==p;
    const int dw=active?activeW:dotW;
    if(active)renderer.fillRect(dx,dotY,dw,4,true);
    else renderer.drawRect(dx,dotY,dw,4,true);
    dx+=dw+gap;
  }
  const auto pageLabel=std::to_string(carouselState_.pageIndex()+1)+"/"+std::to_string(total)+"  "+title(p);
  UITheme::drawCenteredWrappedText(renderer,Rect{x,footer+1,width,small+3},UI_10_FONT_ID,pageLabel.c_str(),1);
  const char* prev=!quick&&p==Books&&count==1?"":tr(STR_DIR_UP);
  const char* next=!quick&&p==Books&&count==1?"":tr(STR_DIR_DOWN);
  const bool swapped=mappedInput.isNavDirectionSwapped();
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_SELECT),swapped?next:prev,swapped?prev:next);
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);
  renderer.displayBuffer(forceCarouselRefresh_?HalDisplay::FULL_REFRESH:!firstRenderDone?HalDisplay::HALF_REFRESH:HalDisplay::FAST_REFRESH);forceCarouselRefresh_=false;firstRenderDone=true;
}

void HomeActivity::loopBookOptions(){
  using B=MappedInputManager::Button;
  if(mappedInput.wasReleased(B::Back)){RenderLock lock;bookOption_=-1;requestUpdate();return;}
  if(mappedInput.wasReleased(B::Confirm)){
    if(bookOption_<0||bookOption_>=static_cast<int>(recentBooks.size())){RenderLock lock;bookOption_=-1;requestUpdate();return;}
    if(bookOptionRow_==0){onRecentBookSelected(recentBooks[bookOption_].path);return;}
    if(bookOptionRow_==1){RenderLock lock;bookOptionFailed_=!LibraryListActivity::toggleFavorite(recentBooks[bookOption_].path,bookFavorite_);requestUpdate();return;}
    if(auto a=makeUniqueNoThrow<LibraryListActivity>(renderer,mappedInput,true))activityManager.replaceActivity(std::move(a));
    return;
  }
  RenderLock lock;
  if(mappedInput.wasReleased(B::NavPrevious))bookOptionRow_=(bookOptionRow_+2)%3;
  else if(mappedInput.wasReleased(B::NavNext))bookOptionRow_=(bookOptionRow_+1)%3;
  else return;
  requestUpdate();
}
void HomeActivity::renderBookOptions(){
  renderer.clearScreen();const auto a=UITheme::getInstance().getScreenSafeArea(renderer,true);const auto& m=UITheme::getInstance().getMetrics();
  const int x=a.x+12,w=a.width-24,sm=renderer.getLineHeight(UI_10_FONT_ID),lh=renderer.getLineHeight(UI_12_FONT_ID),rh=std::max(40,lh+12);
  int y=a.y+m.topPadding+m.headerHeight+8;const int end=a.y+a.height-sm-8;
  GUI.drawHeader(renderer,UITheme::getInstance().getHeaderRect(renderer,true),local("หนังสือ","Book options"),nullptr,false);
  if(bookOption_>=0&&bookOption_<static_cast<int>(recentBooks.size())){
    const auto& b=recentBooks[bookOption_];const int h=std::min(176,std::max(0,end-y-3*rh-3*lh-20));
    if(h>=64){const int cw=std::min(w,h*2/3);if(!drawCarouselCover(b,x+(w-cw)/2,y,cw,h,false))companionMenu::icon(renderer,companionMenu::Icon::Book,x+(w-32)/2,y+(h-32)/2);y+=h+8;}
    UITheme::drawCenteredWrappedText(renderer,Rect{x,y,w,2*lh},UI_12_FONT_ID,b.title.empty()?b.path.c_str():b.title.c_str(),2);y+=2*lh+5;
    UITheme::drawCenteredWrappedText(renderer,Rect{x,y,w,sm},UI_10_FONT_ID,b.author.c_str(),1);y+=sm+5;
    const char* labels[]={local("เปิดหนังสือ","Open book"),bookFavorite_?local("ลบรายการโปรด","Remove favorite"):local("เพิ่มรายการโปรด","Add favorite"),local("ดูรายการโปรด","View favorites")};
    const auto rows=pocketCarousel::Rows::make(end-y,3,bookOptionRow_,rh,rh);
    for(int i=rows.first;i<rows.first+rows.count;++i,y+=rows.height)companionMenu::textRow(renderer,x,y,w,rows.height,i==bookOptionRow_,labels[i]);
  }
  if(bookOptionFailed_)UITheme::drawCenteredWrappedText(renderer,Rect{x,end,w,sm},UI_10_FONT_ID,tr(STR_POCKET_SAVE_ERROR),1);
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_SELECT),tr(STR_DIR_UP),tr(STR_DIR_DOWN));GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);renderer.displayBuffer();
}
