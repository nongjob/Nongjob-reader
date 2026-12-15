#include "CalmDashboardActivity.h"
#include "PersonalMenuModel.h"
#include "activities/home/PocketCarouselModel.h"
#include <I18n.h>
#include <algorithm>
#include "CrossPointSettings.h"
#include "activities/boot_sleep/SmartSleepDashboard.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include "activities/home/CompanionMenuUi.h"
#include "activities/home/PersonalContent.h"
#include "PublicReadyActivity.h"
#include <Memory.h>

namespace {

constexpr int sleepCount=static_cast<int>(personal::SleepStyle::Count),verseCount=static_cast<int>(personal::VerseStyle::Count),studioCount=sleepCount+verseCount;
const char* studioName(int n){return n<sleepCount?smartSleep::sleepStyleName(static_cast<personal::SleepStyle>(n)):smartSleep::verseStyleName(static_cast<personal::VerseStyle>(n-sleepCount));}
using Style=calmDashboard::CarouselStyle;
struct Pack { const char* name; const char* description; uint8_t system; calmDashboard::MenuTheme menu; int widget; bool dark; int style=-1; };
constexpr Pack packs[]={
  {"Soft","Rounded / gentle selection",CrossPointSettings::ROUNDEDRAFF,calmDashboard::MenuTheme::Cards,1,false,0},
  {"Classic","Clean lists / solid selection",CrossPointSettings::CLASSIC,calmDashboard::MenuTheme::System,0,false,1},
  {"Pixel","Square frames / segmented progress",CrossPointSettings::CLASSIC,calmDashboard::MenuTheme::Minimal,0,false,2},
  {"Editorial","Large title / book-first",CrossPointSettings::LYRA,calmDashboard::MenuTheme::CoverFocus,1,false,3},
  {"Ink","Minimal lines / quiet reading",CrossPointSettings::LYRA,calmDashboard::MenuTheme::Minimal,2,false,4},
  {"Night","Dark screen / clean lists",CrossPointSettings::LYRA,calmDashboard::MenuTheme::Minimal,0,true,5},
  {"Original","Classic / simple clock",CrossPointSettings::CLASSIC,calmDashboard::MenuTheme::System,0,false},
  {"Paper","Airy lists / reading focus",CrossPointSettings::LYRA,calmDashboard::MenuTheme::Minimal,1,false},
  {"Studio","Rounded cards / dashboard",CrossPointSettings::ROUNDEDRAFF,calmDashboard::MenuTheme::Cards,3,false},
  {"Bookshelf","Cover-first / reading focus",CrossPointSettings::LYRA,calmDashboard::MenuTheme::CoverFocus,1,false},
  {"Midnight","Minimal / dark sleep screen",CrossPointSettings::LYRA,calmDashboard::MenuTheme::Minimal,0,true},
  {"Nongjob","Unified E-ink / reader first",CrossPointSettings::NONGJOB,calmDashboard::MenuTheme::Minimal,1,false,0}
};
constexpr int packCount=sizeof(packs)/sizeof(packs[0]);
const char* presetName(int p){
  const char* labels[]={tr(STR_CALM_PRESET_CALM),tr(STR_CALM_PRESET_READER),tr(STR_CALM_PRESET_BIBLE),tr(STR_CALM_PRESET_DASH)};
  return labels[p];
}
}
void CalmDashboardActivity::onEnter(){
  Activity::onEnter();prefs_=smartSleep::loadPreferences();
  for(int i=0;i<4;++i)if(prefs_.mask==calmDashboard::presets[i])preset_=i;
  if(entry_==Entry::Content)openContentPicker();
  else if(entry_==Entry::Screensavers)openStudioPicker();
  else if(entry_==Entry::Themes){pack_=packCount-1;packPicker_=true;}
  requestUpdate();
}
void CalmDashboardActivity::openContentPicker(){
  contentIndex_=static_cast<int>(prefs_.contentPack);contentPicker_=true;failed_=false;
  for(int i=0;i<static_cast<int>(personal::Pack::Count);++i)contentStatus_[i]=personal::packStatus(static_cast<personal::Pack>(i));
}
void CalmDashboardActivity::openStudioPicker(){
  studio_=true;studioPreview_=false;
  studioIndex_=SETTINGS.sleepScreen==CrossPointSettings::DAILY_SCRIPTURE?sleepCount+static_cast<int>(prefs_.verseStyle):static_cast<int>(prefs_.sleepStyle);
}
void CalmDashboardActivity::applyPack(){
  auto candidate=prefs_;const auto& p=packs[pack_];
  candidate.menuTheme=p.menu;candidate.mask=calmDashboard::presets[p.widget];candidate.dark=p.dark;candidate.home=true;
  if(p.style>=0){candidate.carousel=true;candidate.carouselStyle=static_cast<Style>(p.style);}
  failed_=!smartSleep::savePreferences(candidate);
  if(!failed_){
    prefs_=candidate;preset_=p.widget;
    SETTINGS.uiTheme=p.system;
    if(p.style>=0&&SETTINGS.slideSwitchAction!=CrossPointSettings::SLIDE_SWITCH_NIGHT_MODE)SETTINGS.screenInverted=p.dark;
    SETTINGS.saveToFile();UITheme::getInstance().reload();packPicker_=false;packPreview_=false;
    if(entry_==Entry::Themes){finish();return;}
  }
  requestUpdate();
}
void CalmDashboardActivity::change(){
  const int action=personalMenu::groupAction(group_,selected_);if(action<0)return;
  if(action==21){if(auto a=makeUniqueNoThrow<PublicReadyActivity>(renderer,mappedInput))startActivityForResult(std::move(a),[this](const ActivityResult&){prefs_=smartSleep::loadPreferences();requestUpdate();});return;}
  if(action==12){preview_=true;requestUpdate();return;}
  if(action==19){openStudioPicker();requestUpdate();return;}
  auto candidate=prefs_;
  if(action==0){pack_=packCount-1;packPicker_=true;requestUpdate();return;}
  if(action==22)candidate.today=!candidate.today;
  else if(action==20)candidate.shuffleSleep=!candidate.shuffleSleep;
  else if(action==17){
    openContentPicker();
    requestUpdate();return;
  }
  else if(action==18)candidate.games=!candidate.games;
  else if(action==16)candidate.carousel=!candidate.carousel;
  else if(action==15){preset_=(preset_+1)%4;candidate.mask=calmDashboard::presets[preset_];}
  else if(action<=8)candidate.toggle(uint16_t(1u<<(action-1)));
  else if(action==9)candidate.dark=!candidate.dark;
  else if(action==10)candidate.buddhist=!candidate.buddhist;
  else if(action==11)candidate.home=!candidate.home;
  else if(action==13)candidate.toggle(calmDashboard::Cover);
  else if(action==14)candidate.menuTheme=static_cast<calmDashboard::MenuTheme>((static_cast<unsigned>(candidate.menuTheme)+1)%4);
  failed_=!smartSleep::savePreferences(candidate);
  if(!failed_)prefs_=candidate;
  requestUpdate();
}
void CalmDashboardActivity::loop(){
  using B=MappedInputManager::Button;
  if(entry_==Entry::Carousel){
    using namespace pocketCarousel;
    if(mappedInput.wasReleased(B::Back)){finish();return;}
    if(mappedInput.wasLongPressed(B::Confirm,700)){
      if(carouselIndex_>0&&carouselIndex_<3){prefs_.pageOrder=moveOptionalUp(prefs_.pageOrder,carouselIndex_);--carouselIndex_;}
      requestUpdate();return;
    }
    if(mappedInput.wasReleased(B::Confirm)){
      if(carouselIndex_<3){
        const int page=optionalOrders[validOrder(prefs_.pageOrder)][carouselIndex_];
        if(page==Calendar)prefs_.today=!prefs_.today;
        else if(page==Bible)prefs_.dailyVisible=!prefs_.dailyVisible;
        else prefs_.games=!prefs_.games;
      }else if(carouselIndex_==3){prefs_.pageOrder=0;prefs_.today=true;prefs_.games=true;prefs_.dailyVisible=true;}
      else{failed_=!smartSleep::savePreferences(prefs_);if(!failed_){finish();return;}}
    }else if(mappedInput.wasReleased(B::NavPrevious))carouselIndex_=(carouselIndex_+4)%5;
    else if(mappedInput.wasReleased(B::NavNext))carouselIndex_=(carouselIndex_+1)%5;
    else return;
    requestUpdate();return;
  }
  if(contentPicker_){
    constexpr int n=static_cast<int>(personal::Pack::Count);
    if(mappedInput.wasReleased(B::Back)){if(entry_==Entry::Content){finish();return;}contentPicker_=false;requestUpdate();return;}
    if(mappedInput.wasReleased(B::Confirm)){applyContentPack();return;}
    if(mappedInput.wasReleased(B::NavPrevious))contentIndex_=(contentIndex_+n-1)%n;
    else if(mappedInput.wasReleased(B::NavNext))contentIndex_=(contentIndex_+1)%n;
    else return;
    requestUpdate();return;
  }
  if(studio_){
    if(mappedInput.wasReleased(B::Back)){if(studioPreview_)studioPreview_=false;else if(entry_==Entry::Screensavers){finish();return;}else studio_=false;requestUpdate();return;}
    if(mappedInput.wasReleased(B::Confirm)){if(studioPreview_)applyStudio();else{studioPreview_=true;requestUpdate();}return;}
    if(mappedInput.wasReleased(B::NavPrevious))studioIndex_=(studioIndex_+studioCount-1)%studioCount;
    else if(mappedInput.wasReleased(B::NavNext))studioIndex_=(studioIndex_+1)%studioCount;
    else return;
    requestUpdate();return;
  }
  if(packPreview_){
    if(mappedInput.wasReleased(B::Back)){packPreview_=false;requestUpdate();return;}
    if(mappedInput.wasReleased(B::Confirm)){applyPack();return;}
    if(mappedInput.wasReleased(B::NavPrevious))pack_=(pack_+packCount-1)%packCount;
    else if(mappedInput.wasReleased(B::NavNext))pack_=(pack_+1)%packCount;
    else return;
    requestUpdate();return;
  }
  if(packPicker_){
    if(mappedInput.wasReleased(B::Back)){if(entry_==Entry::Themes){finish();return;}packPicker_=false;requestUpdate();return;}
    if(mappedInput.wasReleased(B::Confirm)){packPreview_=true;requestUpdate();return;}
    if(mappedInput.wasReleased(B::NavPrevious))pack_=(pack_+packCount-1)%packCount;
    else if(mappedInput.wasReleased(B::NavNext))pack_=(pack_+1)%packCount;
    else return;
    requestUpdate();return;
  }
  if(preview_){
    if(mappedInput.wasReleased(B::Back)||mappedInput.wasReleased(B::Confirm)){preview_=false;requestUpdate();}
    return;
  }
  if(mappedInput.wasReleased(B::Back)){if(group_>=0){group_=-1;requestUpdate();return;}finish();return;}
  if(group_<0){
    if(mappedInput.wasReleased(B::Confirm)){group_=groupSelected_;selected_=0;requestUpdate();return;}
    if(mappedInput.wasReleased(B::NavPrevious)){groupSelected_=(groupSelected_+2)%3;requestUpdate();}
    else if(mappedInput.wasReleased(B::NavNext)){groupSelected_=(groupSelected_+1)%3;requestUpdate();}
    return;
  }
  const int count=personalMenu::groupCount(group_);
  if(mappedInput.wasReleased(B::Confirm)){change();return;}
  if(mappedInput.wasReleased(B::NavPrevious)){selected_=(selected_+count-1)%count;requestUpdate();}
  else if(mappedInput.wasReleased(B::NavNext)){selected_=(selected_+1)%count;requestUpdate();}
}
void CalmDashboardActivity::render(RenderLock&&){
  if(entry_==Entry::Carousel){renderCarouselEditor();return;}
  if(contentPicker_){renderContentPicker();return;}
  if(studio_){renderStudioPicker();return;}
  if(packPreview_){renderPackPreview();return;}
  if(preview_){smartSleep::renderPreview(renderer,prefs_);renderer.displayBuffer();return;}
  renderer.clearScreen();
  const auto& m=UITheme::getInstance().getMetrics();const auto area=UITheme::getInstance().getContentArea(renderer);
  const int lh=renderer.getLineHeight(UI_10_FONT_ID),body=renderer.getLineHeight(UI_12_FONT_ID),rh=2*body+10;
  const int top=m.topPadding+m.headerHeight+m.verticalSpacing,bottom=area.y+area.height-m.buttonHintsHeight-lh-12;
  const bool th=I18N.getLanguage()==Language::TH;
  const char* groups[]={th?"ทั่วไป":"General",th?"หน้าหลัก":"Home screen",th?"หน้าพักจอและวิดเจ็ต":"Sleep & widgets"};
  GUI.drawHeader(renderer,Rect{0,m.topPadding,renderer.getScreenWidth(),m.headerHeight},packPicker_?(th?"ธีม":"Themes"):group_>=0?groups[group_]:(th?"ปรับแต่งเครื่อง":"Personalize"),nullptr,false);
  if(packPicker_){
    const int width=area.width-20,x=area.x+10,body=renderer.getLineHeight(UI_12_FONT_ID);
    const int row=std::max(1,body+lh+18),visible=std::max(1,(bottom-top)/row);
    const int first=std::max(0,std::min(pack_-visible/2,packCount-visible));
    for(int i=first;i<packCount&&i<first+visible;++i){
      const int y=top+(i-first)*row;const bool active=i==pack_;
      if(active)renderer.drawRoundedRect(x,y,width,row-3,2,8,true);
      renderer.drawText(UI_12_FONT_ID,x+12,y+4,packs[i].name);
      if(row>=body+lh+12)renderer.drawText(UI_10_FONT_ID,x+12,y+body+7,packs[i].description);
    }
    const auto pos=std::to_string(pack_+1)+"/"+std::to_string(packCount)+"  |  "+tr(STR_PREVIEW);
    renderer.drawCenteredText(UI_10_FONT_ID,bottom+2,failed_?tr(STR_POCKET_SAVE_ERROR):pos.c_str());
    const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_SELECT),tr(STR_DIR_UP),tr(STR_DIR_DOWN));
    GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);renderer.displayBuffer();return;
  }
  if(group_<0){
    const int height=std::max(1,std::min(104,(bottom-top)/3));
    for(int i=0;i<3&&top+(i+1)*height<=bottom;++i){
      const int y=top+i*height;const bool active=i==groupSelected_;
      companionMenu::row(renderer,area.x+12,y,area.width-24,height,calmDashboard::MenuTheme::Cards,active,groups[i],i==0?companionMenu::Icon::Book:i==1?companionMenu::Icon::Grid:companionMenu::Icon::Weather);
    }
    const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_SELECT),tr(STR_DIR_UP),tr(STR_DIR_DOWN));
    GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);renderer.displayBuffer();return;
  }
  const int count=personalMenu::groupCount(group_);
  const char* labels[]={I18N.getLanguage()==Language::TH?"ชุดธีมสำเร็จรูป":"Theme packs",tr(STR_CLOCK),tr(STR_CALM_DATE),tr(STR_BATTERY),tr(STR_POCKET_WEATHER),tr(STR_DAILY_VERSE),tr(STR_READING_GOAL),tr(STR_POCKET_CALENDAR),tr(STR_BIBLE_PLAN_TRACKER),tr(STR_DARK),tr(STR_CALM_ERA),tr(STR_CALM_HOME),tr(STR_PREVIEW),tr(STR_CALM_COVER),tr(STR_CALM_MENU_THEME),tr(STR_CALM_PRESET),I18N.getLanguage()==Language::TH?"หน้าหลัก Carousel":"Carousel home",I18N.getLanguage()==Language::TH?"ชุดเนื้อหารายวัน":"Daily content pack",I18N.getLanguage()==Language::TH?"แสดงหน้าเกม":"Show games page","Screensaver Studio",I18N.getLanguage()==Language::TH?"สุ่มหน้าพักจอ":"Shuffle screensaver",I18N.getLanguage()==Language::TH?"เริ่มต้นและช่วยเหลือ":"Getting started & support",I18N.getLanguage()==Language::TH?"แสดงหน้า Today":"Show Today page"};
  const int rows=std::max(1,(bottom-top)/rh),first=std::max(0,std::min(selected_-rows/2,count-rows));
  auto yes=[](bool v){return v?tr(STR_ENABLED):tr(STR_DISABLED);};
  for(int i=first;i<count&&i<first+rows;++i){
    const int action=personalMenu::groupAction(group_,i);
    std::string text=labels[action];
    if(action==22){text+=": ";text+=yes(prefs_.today);}
    else if(action==20){text+=": ";text+=yes(prefs_.shuffleSleep);}
    else if(action==19){text+=": ";text+=SETTINGS.sleepScreen==CrossPointSettings::DAILY_SCRIPTURE?smartSleep::verseStyleName(prefs_.verseStyle):smartSleep::sleepStyleName(prefs_.sleepStyle);}
    else if(action==17){text+=": ";text+=personal::packName(prefs_.contentPack);}
    else if(action==18){text+=": ";text+=yes(prefs_.games);}
    else if(action==16){text+=": ";text+=yes(prefs_.carousel);}
    else if(action==15){text+=": ";text+=prefs_.mask==calmDashboard::presets[preset_]?presetName(preset_):tr(STR_CALM_CUSTOM);}
    else if(action>=1&&action<=8){text+=": ";text+=yes(prefs_.has(1u<<(action-1)));}
    else if(action>=9&&action<=11){text+=": ";text+=action==9?yes(prefs_.dark):action==10?(prefs_.buddhist?"BE":"CE"):yes(prefs_.home);}
    else if(action==13){text+=": ";text+=yes(prefs_.has(calmDashboard::Cover));}
    else if(action==14){const char* names[]={tr(STR_CALM_SYSTEM),tr(STR_CALM_MINIMAL),tr(STR_CALM_CARDS),tr(STR_CALM_COVER_FOCUS)};text+=": ";text+=names[static_cast<unsigned>(prefs_.menuTheme)];}
    const int y=top+(i-first)*rh;
    companionMenu::textRow(renderer,area.x+6,y,area.width-12,rh,i==selected_,text.c_str());
  }
  renderer.drawCenteredText(UI_10_FONT_ID,bottom+2,failed_?tr(STR_POCKET_SAVE_ERROR):tr(STR_CALM_SLEEP_HINT));
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_SELECT),tr(STR_DIR_UP),tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);
  renderer.displayBuffer();
}

void CalmDashboardActivity::renderPackPreview(){
  // Preview is a monochrome sample, not a mutation of the global theme.
  // Night previews reverse the sample panel only; no SD write until Apply.
  renderer.clearScreen();
  const auto& m=UITheme::getInstance().getMetrics();
  const auto safe=UITheme::getInstance().getScreenSafeArea(renderer,true);
  const auto& p=packs[pack_];
  const bool th=I18N.getLanguage()==Language::TH;
  const int x=safe.x+16,w=safe.width-32,lh=renderer.getLineHeight(UI_10_FONT_ID),body=renderer.getLineHeight(UI_12_FONT_ID);
  const int top=safe.y+m.topPadding+m.headerHeight+8,bottom=safe.y+safe.height-lh-8;
  GUI.drawHeader(renderer,UITheme::getInstance().getHeaderRect(renderer,true),tr(STR_PREVIEW),nullptr,false);
  int y=top;
  UITheme::drawCenteredWrappedText(renderer,Rect{x,y,w,body+4},UI_12_FONT_ID,p.name,1);y+=body+8;
  UITheme::drawCenteredWrappedText(renderer,Rect{x,y,w,lh+4},UI_10_FONT_ID,p.description,1);y+=lh+10;
  const int panel=bottom-y-2*(lh+7);
  if(panel>=120&&w>=120){
    const bool dark=p.style==5,soft=p.style==0||p.menu==calmDashboard::MenuTheme::Cards,pixel=p.style==2,ink=p.style==4;
    const int px=x+8,pw=w-16;
    renderer.fillRect(px,y,pw,panel,dark);
    renderer.drawRect(px,y,pw,panel,!dark);
    int yy=y+10;
    UITheme::drawCenteredWrappedText(renderer,Rect{px+5,yy,pw-10,body+4},UI_12_FONT_ID,th?"หนังสือของฉัน":"My books",1,!dark);yy+=body+12;
    const int ch=std::max(25,std::min(p.style==3?160:122,panel-2*body-3*lh-58));
    const int cw=std::max(18,ch*2/3),cx=px+(pw-cw)/2;
    renderer.drawRect(cx,yy,cw,ch,2,!dark);
    renderer.drawLine(cx+5,yy+ch/3,cx+cw-6,yy+ch/3,!dark);
    renderer.drawLine(cx+5,yy+ch/3+7,cx+cw-6,yy+ch/3+7,!dark);
    yy+=ch+6;
    UITheme::drawCenteredWrappedText(renderer,Rect{px+5,yy,pw-10,lh+2},UI_10_FONT_ID,"42%",1,!dark);yy+=lh+6;
    const int bw=pw-26,bx=px+13;
    renderer.drawRect(bx,yy,bw,5,!dark);
    if(pixel){const int step=std::max(3,bw/12);for(int i=0;i<bw*42/100;i+=step)renderer.fillRect(bx+1+i,yy+1,std::min(step-2,bw-2-i),3,!dark);}
    else renderer.fillRect(bx+1,yy+1,(bw-2)*42/100,3,!dark);
    yy+=12;
    if(yy+body+8<=y+panel-6){
      const int rh=body+8;
      if(soft)renderer.drawRoundedRect(bx,yy,bw,rh,2,7,!dark);
      else if(pixel)renderer.drawRect(bx,yy,bw,rh,2,!dark);
      else if(ink)renderer.drawLine(bx,yy+rh,bx+bw,yy+rh,!dark);
      else renderer.fillRect(bx,yy,bw,rh,!dark);
      UITheme::drawCenteredWrappedText(renderer,Rect{bx,yy,bw,rh},UI_12_FONT_ID,tr(STR_CONTINUE_READING),1,(soft||pixel||ink)?!dark:dark);
    }
    y+=panel+6;
  }
  const auto pos=std::to_string(pack_+1)+"/"+std::to_string(packCount);
  UITheme::drawCenteredWrappedText(renderer,Rect{x,bottom-2*lh-6,w,lh+2},UI_10_FONT_ID,pos.c_str(),1);
  UITheme::drawCenteredWrappedText(renderer,Rect{x,bottom-lh-2,w,lh+2},UI_10_FONT_ID,failed_?tr(STR_POCKET_SAVE_ERROR):th?"OK ใช้ธีมนี้ | Back ยกเลิก":"OK apply | Back cancel",1);
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),th?"ใช้ธีม":"Apply",tr(STR_DIR_LEFT),tr(STR_DIR_RIGHT));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);
  renderer.displayBuffer();
}

void CalmDashboardActivity::applyStudio(){
  auto candidate=prefs_;
  if(studioIndex_<sleepCount)candidate.sleepStyle=static_cast<personal::SleepStyle>(studioIndex_);
  else candidate.verseStyle=static_cast<personal::VerseStyle>(studioIndex_-sleepCount);
  failed_=!smartSleep::savePreferences(candidate);
  if(!failed_){
    prefs_=candidate;
    SETTINGS.sleepScreen=studioIndex_<sleepCount?CrossPointSettings::SMART_DASHBOARD:CrossPointSettings::DAILY_SCRIPTURE;
    SETTINGS.saveToFile();studio_=studioPreview_=false;
    if(entry_==Entry::Screensavers){finish();return;}
  }
  requestUpdate();
}
void CalmDashboardActivity::renderStudioPicker(){
  auto candidate=prefs_;
  if(studioPreview_){
    if(studioIndex_<sleepCount){candidate.sleepStyle=static_cast<personal::SleepStyle>(studioIndex_);smartSleep::renderPreview(renderer,candidate);}
    else{candidate.verseStyle=static_cast<personal::VerseStyle>(studioIndex_-sleepCount);smartSleep::renderScripturePreview(renderer,candidate);}
    renderer.displayBuffer();return;
  }
  renderer.clearScreen();const auto& m=UITheme::getInstance().getMetrics();const auto a=UITheme::getInstance().getScreenSafeArea(renderer,true);
  const bool th=I18N.getLanguage()==Language::TH;
  const int x=a.x+12,w=a.width-24,lh=renderer.getLineHeight(UI_10_FONT_ID),body=renderer.getLineHeight(UI_12_FONT_ID);
  int y=a.y+m.topPadding+m.headerHeight+8;const int end=a.y+a.height-2*lh-16;
  GUI.drawHeader(renderer,UITheme::getInstance().getHeaderRect(renderer,true),"Screensaver Studio",nullptr,false);
  const int row=std::max(38,body+8),visible=std::max(1,(end-y)/row),first=std::max(0,std::min(studioIndex_-visible/2,studioCount-visible));
  for(int i=first;i<studioCount&&i<first+visible&&y+row<=end;++i,y+=row){
    companionMenu::textRow(renderer,x,y,w,row,i==studioIndex_,studioName(i),1);
  }
  const std::string pos=std::to_string(studioIndex_+1)+"/"+std::to_string(studioCount);
  renderer.drawCenteredText(UI_10_FONT_ID,end+2,pos.c_str());
  renderer.drawCenteredText(UI_10_FONT_ID,end+lh+5,failed_?tr(STR_POCKET_SAVE_ERROR):th?"OK ดูตัวอย่าง":"OK preview");
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_PREVIEW),tr(STR_DIR_UP),tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);renderer.displayBuffer();
}

void CalmDashboardActivity::applyContentPack(){
  auto candidate=prefs_;candidate.contentPack=static_cast<personal::Pack>(contentIndex_);
  // Selection never installs, removes or rewrites a user's content files.
  // Do not leave an explicit Bible sleep screen selected when switching
  // to a different pack; the user can still reselect it in Studio.
  failed_=!smartSleep::savePreferences(candidate);
  if(!failed_){
    prefs_=candidate;
    if(candidate.contentPack!=personal::Pack::Bible&&SETTINGS.sleepScreen==CrossPointSettings::DAILY_SCRIPTURE){
      SETTINGS.sleepScreen=CrossPointSettings::SMART_DASHBOARD;SETTINGS.saveToFile();
    }
    contentPicker_=false;
    if(entry_==Entry::Content){finish();return;}
  }
  requestUpdate();
}
void CalmDashboardActivity::renderContentPicker(){
  renderer.clearScreen();const auto& m=UITheme::getInstance().getMetrics();
  const auto a=UITheme::getInstance().getScreenSafeArea(renderer,true);const bool th=I18N.getLanguage()==Language::TH;
  const int x=a.x+12,w=a.width-24,lh=renderer.getLineHeight(UI_10_FONT_ID),body=renderer.getLineHeight(UI_12_FONT_ID);
  int y=a.y+m.topPadding+m.headerHeight+8;const int end=a.y+a.height-3*lh-14;
  GUI.drawHeader(renderer,UITheme::getInstance().getHeaderRect(renderer,true),th?"ชุดเนื้อหารายวัน":"Daily content packs",nullptr,false);
  constexpr int n=static_cast<int>(personal::Pack::Count);
  const int row=std::max(38,body+lh+12),visible=std::max(1,(end-y)/row),first=std::max(0,std::min(contentIndex_-visible/2,n-visible));
  for(int i=first;i<n&&i<first+visible&&y+row<=end;++i,y+=row){
    const auto p=static_cast<personal::Pack>(i);const bool focus=i==contentIndex_;
    if(focus){renderer.drawRoundedRect(x,y,w,row-3,2,6,true);renderer.fillRect(x+5,y+6,3,row-14,true);}
    else renderer.drawLine(x+8,y+row-1,x+w-8,y+row-1,true);
    companionMenu::icon(renderer,i==0?companionMenu::Icon::Moon:p==personal::Pack::Tarot?companionMenu::Icon::Cards:companionMenu::Icon::Book,x+14,y+(row-32)/2);
    std::string label=personal::packName(p);if(p==prefs_.contentPack)label+=" *";
    renderer.drawText(UI_12_FONT_ID,x+58,y+3,renderer.truncatedText(UI_12_FONT_ID,label.c_str(),w-70).c_str());
    std::string status;
    if(i==0)status=th?"ซ่อนหน้า Daily":"Hide Daily page";
    else if(contentStatus_[i]<0)status=th?"ยังไม่มีข้อมูลหรือไฟล์ไม่ถูกต้อง":"Missing or invalid index";
    else if(p==personal::Pack::Bible)status=th?"พบสารบัญ Bible TXT":"Bible TXT index found";
    else status=std::to_string(contentStatus_[i])+(th?" รายการในสารบัญ":" indexed entries");
    renderer.drawText(UI_10_FONT_ID,x+58,y+body+5,renderer.truncatedText(UI_10_FONT_ID,status.c_str(),w-70).c_str());
  }
  UITheme::drawCenteredWrappedText(renderer,Rect{x,end+2,w,lh+2},UI_10_FONT_ID,failed_?tr(STR_POCKET_SAVE_ERROR):th?"* ชุดปัจจุบัน | OK เลือก":"* Current pack | OK select",1);
  UITheme::drawCenteredWrappedText(renderer,Rect{x,end+lh+5,w,2*lh},UI_10_FONT_ID,th?"ไม่ลบข้อมูลเมื่อเปลี่ยนชุด":"Switching packs keeps your files",2);
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_SELECT),tr(STR_DIR_UP),tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);renderer.displayBuffer();
}

void CalmDashboardActivity::renderCarouselEditor(){
  using namespace pocketCarousel;
  renderer.clearScreen();
  const auto a=UITheme::getInstance().getScreenSafeArea(renderer,true);
  const auto& m=UITheme::getInstance().getMetrics();
  const bool th=I18N.getLanguage()==Language::TH;
  const int x=a.x+12,w=a.width-24,sm=renderer.getLineHeight(UI_10_FONT_ID),lh=renderer.getLineHeight(UI_12_FONT_ID);
  int y=a.y+m.topPadding+m.headerHeight+8;
  const int end=a.y+a.height-4*(sm+4);
  GUI.drawHeader(renderer,UITheme::getInstance().getHeaderRect(renderer,true),th?"จัดหน้า Carousel":"Customize carousel",nullptr,false);
  if(y+sm+5<end){UITheme::drawCenteredWrappedText(renderer,Rect{x,y,w,sm},UI_10_FONT_ID,th?"Home / Library อยู่ก่อนเสมอ":"Home / Library always first",1);y+=sm+5;}
  const auto rows=Rows::make(end-y,5,carouselIndex_,62,lh+10);
  for(int i=rows.first;i<rows.first+rows.count;++i,y+=rows.height){
    std::string label;
    if(i<3){
      const int p=optionalOrders[validOrder(prefs_.pageOrder)][i];
      const bool enabled=p==Calendar?prefs_.today:p==Bible?prefs_.dailyVisible:prefs_.games;
      label=p==Calendar?(th?"วันนี้":"Today"):p==Bible?(th?"รายวัน":"Daily"):(th?"เกม":"Play");
      label+=enabled?"  ON":"  OFF";
      if(p==Bible&&prefs_.contentPack==personal::Pack::None&&enabled)label+=th?" (ยังไม่เลือกชุด)":" (no pack)";
    }else label=i==3?(th?"คืนลำดับเริ่มต้น":"Reset layout"):(th?"บันทึก":"Save layout");
    companionMenu::textRow(renderer,x,y,w,rows.height,i==carouselIndex_,label.c_str(),2);
  }
  UITheme::drawCenteredWrappedText(renderer,Rect{x,end,w,2*sm+4},UI_10_FONT_ID,failed_?tr(STR_POCKET_SAVE_ERROR):th?"OK เปิด/ปิด | OK ค้าง ย้ายขึ้น":"OK toggle | Hold OK move up",2);
  UITheme::drawCenteredWrappedText(renderer,Rect{x,end+2*sm+5,w,sm+4},UI_10_FONT_ID,th?"Tools อยู่ท้าย | Back ยกเลิก":"Tools always last | Back cancels",1);
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_SELECT),tr(STR_DIR_UP),tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);renderer.displayBuffer();
}
