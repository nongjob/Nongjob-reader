#pragma once
#include "activities/Activity.h"
#include "ReaderProfiles.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include <I18n.h>
#include <algorithm>
class ReaderProfileActivity final:public Activity {
  std::string id_;
  bool& active_;
  bool& scoped_;
  int selected_=0,status_=0;
 public:
  ReaderProfileActivity(GfxRenderer& r,MappedInputManager& i,const std::string& path,bool& active,bool& scoped):
    Activity("ReaderProfile",r,i),id_(readerProfile::bookId(path)),active_(active),scoped_(scoped){}
  void onEnter()override{Activity::onEnter();requestUpdate();}
  void loop()override{
    using B=MappedInputManager::Button;
    if(mappedInput.wasReleased(B::Back)){finish();return;}
    if(mappedInput.wasReleased(B::Confirm)){
      bool ok=false;
      if(selected_==0){ok=readerProfile::write(id_,readerProfile::capture());if(ok){active_=true;scoped_=true;}}
      else if(selected_==1){ok=readerProfile::write(id_,readerProfile::capture(),false);if(ok)active_=false;}
      else{
        const int slot=(selected_-2)/2;
        if((selected_-2)%2==0)ok=readerProfile::write(readerProfile::slotId(slot),readerProfile::capture());
        else{
          readerProfile::Profile p;ok=readerProfile::read(readerProfile::slotId(slot),p);
          if(ok){readerProfile::apply(p);finish();return;}
        }
      }
      status_=ok?1:-1;requestUpdate();return;
    }
    if(mappedInput.wasReleased(B::NavPrevious))selected_=(selected_+7)%8;
    else if(mappedInput.wasReleased(B::NavNext))selected_=(selected_+1)%8;
    else return;
    status_=0;requestUpdate();
  }
  void render(RenderLock&&)override{
    renderer.clearScreen();
    const auto& m=UITheme::getInstance().getMetrics();const auto area=UITheme::getInstance().getContentArea(renderer);
    const int lh=renderer.getLineHeight(UI_10_FONT_ID),rh=renderer.getLineHeight(UI_12_FONT_ID)+18;
    const int top=m.topPadding+m.headerHeight+m.verticalSpacing,bottom=area.y+area.height-m.buttonHintsHeight-2*(lh+4);
    GUI.drawHeader(renderer,Rect{0,m.topPadding,renderer.getScreenWidth(),m.headerHeight},tr(STR_READING_PROFILES),nullptr,false);
    const int rows=std::max(1,(bottom-top)/rh),first=std::max(0,std::min(selected_-rows/2,8-rows));
    for(int i=first;i<8&&i<first+rows;++i){
      std::string label=i==0?tr(STR_PROFILE_SAVE_BOOK):i==1?tr(STR_PROFILE_DISABLE_BOOK):
        std::string((i-2)%2==0?tr(STR_PROFILE_SAVE_SLOT):tr(STR_PROFILE_LOAD_SLOT))+" "+char('A'+(i-2)/2);
      const int y=top+(i-first)*rh;const bool active=i==selected_;
      if(active)renderer.fillRect(area.x+6,y,area.width-12,rh-3,true);
      UITheme::drawCenteredWrappedText(renderer,Rect{area.x+12,y,area.width-24,rh-3},UI_12_FONT_ID,label.c_str(),1,!active);
    }
    renderer.drawCenteredText(UI_10_FONT_ID,bottom+2,status_==1?tr(STR_PROFILE_SAVED):status_<0?tr(STR_POCKET_SAVE_ERROR):active_?tr(STR_PROFILE_ACTIVE):tr(STR_PROFILE_INACTIVE));
    const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_SELECT),tr(STR_DIR_UP),tr(STR_DIR_DOWN));
    GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);renderer.displayBuffer();
  }
};
