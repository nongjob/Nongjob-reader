#include "HomeActivity.h"
#include "PocketCompanionActivity.h"
#include "PocketModels.h"
#include "CompanionMenuUi.h"
#include "BibleNavigationActivity.h"
#include "BibleSearchActivity.h"
#include "BiblePlanActivity.h"
#include "BibleHomeActivity.h"
#include "DictionaryLookupActivity.h"
#include "activities/library/LibraryListActivity.h"
#include "activities/settings/CalmDashboardActivity.h"
#include "CrossPointSettings.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include <Bitmap.h>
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
namespace {
using namespace pocketCarousel;
const char* local(const char* th,const char* en){return I18N.getLanguage()==Language::TH?th:en;}
const char* title(int p){
  const char* names[]={tr(STR_LIBRARY),tr(STR_BIBLE_HOME),tr(STR_POCKET_CALENDAR),tr(STR_POCKET_WEATHER),tr(STR_POCKET_GAMES),local("เครื่องมือ","Tools")};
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
  if(carouselState_.quick)return 6;
  switch(carouselState_.page){
    case Books:return 4;
    case Bible:return 7;
    case Calendar:return 4;
    case Weather:return 3;
    case Games:return 3;
    case Tools:return 7+(hasPlugins?1:0)+(hasOpdsServers?1:0);
    default:return 0;
  }
}
const char* HomeActivity::carouselLabel(int row)const{
  using namespace pocketCarousel;
  if(carouselState_.quick){
    const char* labels[]={local("โหมดกลางคืน","Night mode"),local("รีเฟรชจอ","Refresh display"),tr(STR_CAT_READER),tr(STR_FILE_TRANSFER),tr(STR_CALM_SETTINGS),tr(STR_SETTINGS_TITLE)};
    return labels[row];
  }
  switch(carouselState_.page){
    case Books:{const char* l[]={hasContinueReading?tr(STR_CONTINUE_READING):tr(STR_LIBRARY),tr(STR_LIBRARY),local("รายการโปรด","Favorites"),tr(STR_BROWSE_FILES)};return l[row];}
    case Bible:{const char* l[]={local("อ่านพระคัมภีร์ต่อ","Continue scripture"),tr(STR_BIBLE_OLD),tr(STR_BIBLE_NEW),tr(STR_DAILY_VERSE),tr(STR_BIBLE_SEARCH),tr(STR_BIBLE_SAVED),tr(STR_BIBLE_PLAN_TRACKER)};return l[row];}
    case Calendar:{const char* l[]={local("เดือนก่อนหน้า","Previous month"),local("เดือนถัดไป","Next month"),local("วันนี้","Today"),"BE / CE"};return l[row];}
    case Weather:{const char* l[]={local("พยากรณ์เต็ม","Full forecast"),tr(STR_POCKET_LOCATION),local("อัปเดตพยากรณ์","Update forecast")};return l[row];}
    case Games:{const char* l[]={"Sudoku","Blackjack","Tic Tac Toe"};return l[row];}
    case Tools:{const char* l[]={tr(STR_DICT_TRANSLATE),tr(STR_POCKET_STATS),tr(STR_FILE_TRANSFER),local("ตั้งค่าด่วน","Quick settings"),tr(STR_CALM_SETTINGS),tr(STR_SETTINGS_TITLE),tr(STR_CAT_READER)};if(row<7)return l[row];return row==7&&hasPlugins?tr(STR_PLUGINS):tr(STR_OPDS_BROWSER);}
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
  if(carouselState_.quick){
    switch(row){
      case 0:if(SETTINGS.slideSwitchAction!=CrossPointSettings::SLIDE_SWITCH_NIGHT_MODE){SETTINGS.screenInverted=!SETTINGS.screenInverted;SETTINGS.saveToFile();}requestUpdate();return;
      case 1:firstRenderDone=false;requestUpdate();return;
      case 2:activityManager.goToSettings(SettingsSection::Reader);return;
      case 3:onFileTransferOpen();return;
      case 4:theme();return;
      case 5:onSettingsOpen();return;
    }
  }
  switch(carouselState_.page){
    case Books:
      if(row==0&&hasContinueReading&&!recentBooks.empty())onRecentBookSelected(recentBooks.front().path);
      else if(row==0||row==1)onLibraryOpen();
      else if(row==2){if(auto a=makeUniqueNoThrow<LibraryListActivity>(renderer,mappedInput,true))activityManager.replaceActivity(std::move(a));}
      else onFileBrowserOpen();
      return;
    case Bible:
      if(row<=2){if(auto a=makeUniqueNoThrow<BibleNavigationActivity>(renderer,mappedInput,row==0?0:row,row==0))startActivityForResult(std::move(a),nullptr);}
      else if(row==3)activityManager.goToDailyVerse();
      else if(row==4||row==5){if(auto a=makeUniqueNoThrow<BibleSearchActivity>(renderer,mappedInput,row==5))startActivityForResult(std::move(a),nullptr);}
      else onDailyVerseOpen(); // full legacy Bible menu retains all plans, journal and tracker
      return;
    case Calendar:{
      tm today{};if(!dateNow(today))return;
      if(row==3)calendarBE_=!calendarBE_;
      else if(row==2)calendarOffset_=0;
      else{const int now=(today.tm_year+1900)*12+today.tm_mon;calendarOffset_=shiftMonth(now+calendarOffset_,row==0?-1:1)-now;}
      requestUpdate();return;
    }
    case Weather:if(row==0)pocket(2);else if(row==1)pocket(8);else updateCarouselWeather();return;
    case Games:pocket(row==0?7:row==1?6:5);return;
    case Tools:
      switch(row){
        case 0:if(auto a=makeUniqueNoThrow<DictionaryLookupActivity>(renderer,mappedInput))startActivityForResult(std::move(a),nullptr);return;
        case 1:pocket(3);return;
        case 2:onFileTransferOpen();return;
        case 3:carouselState_.quick=true;carouselState_.quickSelected=0;requestUpdate();return;
        case 4:theme();return;
        case 5:onSettingsOpen();return;
        case 6:activityManager.goToSettings(SettingsSection::Reader);return;
        default:if(row==7&&hasPlugins)onPluginsOpen();else onOpdsBrowserOpen();return;
      }
  }
}
void HomeActivity::loopCarousel(){
  using B=MappedInputManager::Button;using namespace pocketCarousel;
  // Keep long press handling isolated from readers and subactivities.
  if(mappedInput.wasLongPressed(B::Confirm,700)){
    if(hasContinueReading&&!recentBooks.empty())onRecentBookSelected(recentBooks.front().path);
    return;
  }
  if(mappedInput.wasReleased(B::Back)){
    {RenderLock lock;carouselState_.back();}requestUpdate();return;
  }
  if(mappedInput.wasReleased(B::Confirm)){activateCarousel(carouselState_.row(carouselCount()));return;}
  RenderLock lock;
  if(mappedInput.wasReleased(B::Left)||mappedInput.wasReleased(B::Right)){
    const int d=mappedInput.wasReleased(B::Left)?-1:1;
    if(carouselState_.quick)carouselState_.stepRow(d,carouselCount());
    else carouselState_.stepPage(d);
  }else if(mappedInput.wasReleased(B::Up)||mappedInput.wasReleased(B::Down)){
    carouselState_.stepRow(mappedInput.wasReleased(B::Up)?-1:1,carouselCount());
  }else return;
  if(carouselState_.page==Bible&&!verseReady_){carouselVerse_.loadDaily();verseReady_=true;}
  requestUpdate();
}
void HomeActivity::renderCarousel(){
  using namespace pocketCarousel;
  using Icon=companionMenu::Icon;
  renderer.clearScreen();
  const auto& m=UITheme::getInstance().getMetrics();
  const auto safe=UITheme::getInstance().getScreenSafeArea(renderer,true);
  const int x=safe.x+12,width=safe.width-24,small=renderer.getLineHeight(UI_10_FONT_ID),lh=renderer.getLineHeight(UI_12_FONT_ID);
  const int footer=safe.y+safe.height-small-8;
  const int top=m.topPadding+m.headerHeight+8,bottom=footer-9;
  int y=top;
  const int count=carouselCount(),sel=carouselState_.row(count);
  const auto p=carouselState_.page;
  const bool quick=carouselState_.quick;
  using Style=calmDashboard::CarouselStyle;
  const bool soft=carouselStyle_==Style::Soft,pixel=carouselStyle_==Style::Pixel,inkStyle=carouselStyle_==Style::Ink;
  const bool editorial=carouselStyle_==Style::Editorial;
  const bool cards=soft||pixel||(!quick&&p==Games);
  const bool coverFocus=editorial||homeWidgets_.theme==calmDashboard::MenuTheme::CoverFocus;
  GUI.drawHeader(renderer,Rect{0,m.topPadding,renderer.getScreenWidth(),m.headerHeight},quick?local("ตั้งค่าด่วน","Quick settings"):title(p),nullptr,false);
  auto centered=[&](const char* s,int font=UI_10_FONT_ID){
    const int h=renderer.getLineHeight(font);
    if(y+h<=bottom)UITheme::drawCenteredWrappedText(renderer,Rect{x,y,width,h},font,s,1);
    y+=h+5;
  };
  const int minRow=std::max(38,lh+10);
  if(editorial&&!quick&&bottom-y>count*minRow+lh+18){
    renderer.drawLine(x,y,x+width,y,2,true);y+=9;
  }
  if(!quick&&p==Books&&!recentBooks.empty()){
    const int coverH=std::min(coverFocus?300:240,std::max(0,bottom-y-count*minRow-2*(small+6)-lh-15));
    if(coverH>=70){
      auto& b=recentBooks.front();
      if(!recentsLoaded){bool loading=false;Rect popup{};loadGridCover(b,226,loading,popup);recentsLoaded=true;if(loading){requestUpdate();return;}}
      const int cw=std::min(width-20,coverH*2/3),cx=x+(width-cw)/2;
      bool drawn=false;
      for(int size:{226,120,400}){
        if(b.coverBmpPath.empty())break;
        HalFile f;const auto path=UITheme::getCoverThumbPath(b.coverBmpPath,size);
        if(Storage.openFileForRead("HOME",path.c_str(),f)){
          Bitmap bm(f);if(bm.parseHeaders()==BmpReaderError::Ok)drawn=renderer.drawBitmap(bm,cx,y,cw,coverH);
          f.close();if(drawn)break;
        }
      }
      if(!drawn){renderer.drawRect(cx,y,cw,coverH);companionMenu::icon(renderer,Icon::Book,cx+(cw-32)/2,y+(coverH-32)/2);}
      y+=coverH+5;centered(b.title.c_str(),UI_12_FONT_ID);
      if(continueReadingProgress>=0){const int progress=std::clamp(continueReadingProgress,0,100);const auto label=std::to_string(progress)+"%";centered(label.c_str());renderer.drawRect(x+20,y,width-40,5);const int n=(width-42)*progress/100;if(n>0){if(pixel){const int seg=std::max(3,(width-42)/12);for(int dx=0;dx<n;dx+=seg)renderer.fillRect(x+21+dx,y+1,std::max(1,std::min(seg-2,n-dx)),3,true);}else renderer.fillRect(x+21,y+1,n,3,true);}y+=10;}
    }
  }else if(!quick&&p==Bible){
    if(!verseReady_){carouselVerse_.loadDaily();verseReady_=true;}
    const int available=bottom-y-std::min(count,5)*minRow-2*(small+5);
    if(available>=lh){
      centered(tr(STR_DAILY_VERSE));centered(carouselVerse_.reference().c_str(),UI_12_FONT_ID);
      const auto& verse=I18N.getLanguage()==Language::TH?carouselVerse_.thai():carouselVerse_.english();
      const int n=std::max(0,std::min(4,(bottom-y-5*minRow)/(lh+3)));
      if(n>0){const auto lines=renderer.wrappedText(UI_12_FONT_ID,verse.empty()?carouselVerse_.thai().c_str():verse.c_str(),width,n);for(const auto& l:lines)centered(l.c_str(),UI_12_FONT_ID);}
    }
  }else if(!quick&&p==Calendar){
    tm today{};
    if(dateNow(today)){
      const int serial=shiftMonth((today.tm_year+1900)*12+today.tm_mon,calendarOffset_),year=serial/12,month=serial%12+1;
      char buf[96];
      const char* enMonths[]={"January","February","March","April","May","June","July","August","September","October","November","December"};
      const char* thMonths[]={"มกราคม","กุมภาพันธ์","มีนาคม","เมษายน","พฤษภาคม","มิถุนายน","กรกฎาคม","สิงหาคม","กันยายน","ตุลาคม","พฤศจิกายน","ธันวาคม"};
      const char* daysLong[]={"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};
      const char* daysThai[]={"วันอาทิตย์","วันจันทร์","วันอังคาร","วันพุธ","วันพฤหัสบดี","วันศุกร์","วันเสาร์"};
      if(bottom-y-count*minRow>=6*(small+4)+3*lh+36){
        snprintf(buf,sizeof(buf),"%02d",today.tm_mday);smartSleep::renderLargeClock(renderer,buf,x,y,width,52);y+=56;
        centered(I18N.getLanguage()==Language::TH?daysThai[today.tm_wday]:daysLong[today.tm_wday]);
      }
      snprintf(buf,sizeof(buf),"%s %d",I18N.getLanguage()==Language::TH?thMonths[month-1]:enMonths[month-1],year+(calendarBE_?543:0));
      centered(buf,UI_12_FONT_ID);
      const int cell=std::min(width/7,std::max(0,(bottom-y-count*minRow-small-12)/6));
      if(cell>=small+2){
        const int cx=x+(width-cell*7)/2;
        const char* days[]={"Su","Mo","Tu","We","Th","Fr","Sa"};
        const char* thDays[]={"อา","จ","อ","พ","พฤ","ศ","ส"};
        for(int i=0;i<7;++i)UITheme::drawCenteredWrappedText(renderer,Rect{cx+i*cell,y,cell,small},UI_10_FONT_ID,I18N.getLanguage()==Language::TH?thDays[i]:days[i],1);
        y+=small+6;renderer.drawLine(cx,y,cx+cell*7,y,true);y+=4;
        for(int d=1;d<=pocket::daysInMonth(year,month);++d){
          const int i=pocket::weekday(year,month,1)+d-1,xx=cx+i%7*cell,yy=y+i/7*cell;
          const bool active=year==today.tm_year+1900&&month==today.tm_mon+1&&d==today.tm_mday;
          if(active)renderer.fillRect(xx+2,yy+2,cell-4,cell-4,true);
          snprintf(buf,sizeof(buf),"%d",d);
          renderer.drawText(UI_10_FONT_ID,xx+(cell-renderer.getTextWidth(UI_10_FONT_ID,buf))/2,yy+(cell-small)/2,buf,!active);
        }y+=6*cell+6;
      }
    }else centered(tr(STR_POCKET_SET_CLOCK));
  }else if(!quick&&p==Weather){
    const int end=bottom-count*minRow-8-(weatherNotice_.empty()?0:small+5);
    if(end>y+small*3){smartSleep::renderForecast(renderer,y,end);y=end+5;}
    if(!weatherNotice_.empty())centered(weatherNotice_.c_str());
  }
  // Every row is reachable, even with larger Thai fonts or small safe areas.
  const int rh=std::max(minRow,std::min(p==Games&&!quick?100:58,(bottom-y)/std::max(1,count)));
  const int visible=std::max(1,(bottom-y)/rh);
  const int first=std::max(0,std::min(sel-visible/2,count-visible));
  if(first>0||first+visible<count){
    const int rail=std::max(1,bottom-y),thumb=std::max(3,rail*std::min(visible,count)/count);
    renderer.fillRect(x+width+3,y+(rail-thumb)*first/std::max(1,count-visible),2,thumb,true);
  }
  for(int i=first;i<count&&i<first+visible&&y+rh<=bottom;++i,y+=rh){
    const bool active=i==sel;
    if(cards){if(pixel)renderer.drawRect(x,y+1,width,rh-3);else renderer.drawRoundedRect(x,y+1,width,rh-3,active?2:1,soft?8:4,true);}
    else if(active&&!inkStyle)renderer.fillRect(x,y+1,width,rh-3,true);
    const bool ink=cards||inkStyle||!active;
    const bool gameIcon=!quick&&p==Games&&rh>=40&&width>=150;
    if(gameIcon)companionMenu::icon(renderer,i==0?Icon::Grid:i==1?Icon::Cards:Icon::Game,x+13,y+(rh-32)/2);
    const int tx=x+(gameIcon?55:10+(cards?4:0));
    std::string text=carouselLabel(i);
    if(quick&&i==0)text+=SETTINGS.screenInverted?"  ON":"  OFF";
    const auto label=renderer.truncatedText(UI_12_FONT_ID,text.c_str(),x+width-20-tx);
    renderer.drawText(UI_12_FONT_ID,tx,y+(rh-lh)/2,label.c_str(),ink,active?EpdFontFamily::BOLD:EpdFontFamily::REGULAR);
    if((cards||inkStyle)&&active)renderer.fillRect(x+3,y+7,pixel?5:3,rh-14,true);
    if(active){const int ax=x+width-12,ay=y+rh/2;renderer.drawLine(ax-4,ay-5,ax+1,ay,ink);renderer.drawLine(ax+1,ay,ax-4,ay+5,ink);}
    if(!cards&&(!active||inkStyle))renderer.drawLine(x,y+rh-1,x+width,y+rh-1,true);
  }
  renderer.drawLine(x,footer-5,x+width,footer-5,true);
  const char* tabs[]={"BOOK","BIBLE","DATE","SKY","PLAY","MORE"};
  for(int i=0;i<Count;++i){
    const int tabW=width/Count,xx=x+i*tabW;
    if(i==p){if(inkStyle||editorial)renderer.fillRect(xx+3,footer+small,tabW-6,2,true);else renderer.fillRect(xx+1,footer-1,tabW-2,small+2,true);}
    const auto label=renderer.truncatedText(UI_10_FONT_ID,tabs[i],tabW-4);
    UITheme::drawCenteredWrappedText(renderer,Rect{xx+1,footer-1,tabW-2,small+2},UI_10_FONT_ID,label.c_str(),1,i!=p||inkStyle||editorial);
  }
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_SELECT),tr(STR_DIR_LEFT),tr(STR_DIR_RIGHT));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);
  renderer.displayBuffer(!firstRenderDone?HalDisplay::HALF_REFRESH:HalDisplay::FAST_REFRESH);firstRenderDone=true;
}
