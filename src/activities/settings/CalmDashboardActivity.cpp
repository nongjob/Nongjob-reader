#include "CalmDashboardActivity.h"
#include <I18n.h>
#include <algorithm>
#include "activities/boot_sleep/SmartSleepDashboard.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace {
constexpr int count=15; // existing settings, cover, independent menu theme
const char* presetName(int p){
  const char* labels[]={tr(STR_CALM_PRESET_CALM),tr(STR_CALM_PRESET_READER),tr(STR_CALM_PRESET_BIBLE),tr(STR_CALM_PRESET_DASH)};
  return labels[p];
}
}
void CalmDashboardActivity::onEnter(){
  Activity::onEnter();prefs_=smartSleep::loadPreferences();
  for(int i=0;i<4;++i)if(prefs_.mask==calmDashboard::presets[i])preset_=i;
  requestUpdate();
}
void CalmDashboardActivity::change(){
  if(selected_==12){preview_=true;requestUpdate();return;}
  auto candidate=prefs_;
  if(selected_==0){preset_=(preset_+1)%4;candidate.mask=calmDashboard::presets[preset_];}
  else if(selected_<=8)candidate.toggle(uint16_t(1u<<(selected_-1)));
  else if(selected_==9)candidate.dark=!candidate.dark;
  else if(selected_==10)candidate.buddhist=!candidate.buddhist;
  else if(selected_==11)candidate.home=!candidate.home;
  else if(selected_==13)candidate.toggle(calmDashboard::Cover);
  else if(selected_==14)candidate.menuTheme=static_cast<calmDashboard::MenuTheme>((static_cast<unsigned>(candidate.menuTheme)+1)%4);
  failed_=!smartSleep::savePreferences(candidate);
  if(!failed_)prefs_=candidate;
  requestUpdate();
}
void CalmDashboardActivity::loop(){
  using B=MappedInputManager::Button;
  if(preview_){
    if(mappedInput.wasReleased(B::Back)||mappedInput.wasReleased(B::Confirm)){preview_=false;requestUpdate();}
    return;
  }
  if(mappedInput.wasReleased(B::Back)){finish();return;}
  if(mappedInput.wasReleased(B::Confirm)){change();return;}
  if(mappedInput.wasReleased(B::NavPrevious)){selected_=(selected_+count-1)%count;requestUpdate();}
  else if(mappedInput.wasReleased(B::NavNext)){selected_=(selected_+1)%count;requestUpdate();}
}
void CalmDashboardActivity::render(RenderLock&&){
  if(preview_){smartSleep::renderPreview(renderer,prefs_);renderer.displayBuffer();return;}
  renderer.clearScreen();
  const auto& m=UITheme::getInstance().getMetrics();const auto area=UITheme::getInstance().getContentArea(renderer);
  const int lh=renderer.getLineHeight(UI_10_FONT_ID),rh=lh+14;
  const int top=m.topPadding+m.headerHeight+m.verticalSpacing,bottom=area.y+area.height-m.buttonHintsHeight-lh-12;
  GUI.drawHeader(renderer,Rect{0,m.topPadding,renderer.getScreenWidth(),m.headerHeight},tr(STR_CALM_SETTINGS),nullptr,false);
  const char* labels[]={tr(STR_CALM_PRESET),tr(STR_CLOCK),tr(STR_CALM_DATE),tr(STR_BATTERY),tr(STR_POCKET_WEATHER),tr(STR_DAILY_VERSE),tr(STR_READING_GOAL),tr(STR_POCKET_CALENDAR),tr(STR_BIBLE_PLAN_TRACKER),tr(STR_DARK),tr(STR_CALM_ERA),tr(STR_CALM_HOME),tr(STR_PREVIEW),tr(STR_CALM_COVER),tr(STR_CALM_MENU_THEME)};
  const int rows=std::max(1,(bottom-top)/rh),first=std::max(0,std::min(selected_-rows/2,count-rows));
  auto yes=[](bool v){return v?tr(STR_ENABLED):tr(STR_DISABLED);};
  for(int i=first;i<count&&i<first+rows;++i){
    std::string text=labels[i];
    if(i==0){text+=": ";text+=prefs_.mask==calmDashboard::presets[preset_]?presetName(preset_):tr(STR_CALM_CUSTOM);}
    else if(i<=8){text+=": ";text+=yes(prefs_.has(1u<<(i-1)));}
    else if(i<=11){text+=": ";text+=i==9?yes(prefs_.dark):i==10?(prefs_.buddhist?"BE":"CE"):yes(prefs_.home);}
    else if(i==13){text+=": ";text+=yes(prefs_.has(calmDashboard::Cover));}
    else if(i==14){const char* names[]={tr(STR_CALM_SYSTEM),tr(STR_CALM_MINIMAL),tr(STR_CALM_CARDS),tr(STR_CALM_COVER_FOCUS)};text+=": ";text+=names[static_cast<unsigned>(prefs_.menuTheme)];}
    const int y=top+(i-first)*rh;const bool active=i==selected_;
    if(active)renderer.fillRect(area.x+6,y,area.width-12,rh-3,true);
    UITheme::drawCenteredWrappedText(renderer,Rect{area.x+10,y,area.width-20,rh-3},UI_10_FONT_ID,text.c_str(),1,!active);
  }
  renderer.drawCenteredText(UI_10_FONT_ID,bottom+2,failed_?tr(STR_POCKET_SAVE_ERROR):tr(STR_CALM_SLEEP_HINT));
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_SELECT),tr(STR_DIR_UP),tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);
  renderer.displayBuffer();
}
