#include "PersonalContentActivity.h"
#include "PocketCarouselModel.h"
#include "TarotArt.h"
#include "CompanionMenuUi.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include <I18n.h>
#include <algorithm>
#include <cstdio>
namespace {const char* loc(const char* th,const char* en){return I18N.getLanguage()==Language::TH?th:en;}}
bool PersonalContentActivity::open(int n){
  if(n<0||n>=count_)return false;
  std::vector<personal::Entry> entry;
  if(!personal::loadWindow(pack_,n,1,entry))return false;
  std::string text;if(!personal::loadText(pack_,entry.front().id,text))return false;
  selected_=n;id_=entry.front().id;title_=entry.front().label;text_=std::move(text);reading_=true;page_=0;return true;
}
void PersonalContentActivity::onEnter(){
  Activity::onEnter();count_=personal::countIndex(pack_);error_=count_<=0;
  if(!error_&&daily_){error_=!personal::daily(pack_,title_,text_,&id_);reading_=!error_;}
  requestUpdate();
}
void PersonalContentActivity::loop(){
  using B=MappedInputManager::Button;
  if(mappedInput.wasReleased(B::Back)){
    if(!reading_||daily_){finish();return;}
    RenderLock lock;reading_=false;text_.clear();error_=false;requestUpdate();return;
  }
  if(!reading_&&!error_&&!daily_&&count_>0){
    const bool back10=mappedInput.wasLongPressed(B::Left,700);
    const bool next10=!back10&&mappedInput.wasLongPressed(B::Right,700);
    if(back10||next10){RenderLock lock;selected_=pocketCarousel::jumpRow(selected_,back10?-1:1,count_);requestUpdate();return;}
  }
  const bool prev=mappedInput.wasReleased(B::Left)||mappedInput.wasReleased(B::Up);
  const bool next=mappedInput.wasReleased(B::Right)||mappedInput.wasReleased(B::Down);
  const bool ok=mappedInput.wasReleased(B::Confirm);
  if(!(prev||next||ok))return;
  RenderLock lock;
  if(error_){
    if(ok){count_=personal::countIndex(pack_);windowFirst_=-1;error_=count_<=0;if(!error_&&daily_){error_=!personal::daily(pack_,title_,text_,&id_);reading_=!error_;}else if(!error_){reading_=false;selected_=std::clamp(selected_,0,count_-1);}}
    else if(count_>0&&!daily_){reading_=false;error_=false;selected_=pocketCarousel::State::wrap(selected_+(prev?-1:1),count_);}
    requestUpdate();return;
  }
  if(reading_){
    if(prev&&page_>0)--page_;
    else if(next&&page_+1<pages_)++page_;
    else if(!daily_&&next&&selected_+1<count_)error_=!open(selected_+1);
    else if(!daily_&&prev&&selected_>0)error_=!open(selected_-1);
  }else if(count_>0){
    if(ok)error_=!open(selected_);
    else selected_=pocketCarousel::State::wrap(selected_+(prev?-1:1),count_);
  }
  requestUpdate();
}
void PersonalContentActivity::render(RenderLock&&){
  renderer.clearScreen();const auto safe=UITheme::getInstance().getScreenSafeArea(renderer,true);
  const auto& m=UITheme::getInstance().getMetrics();
  const int x=safe.x+14,w=safe.width-28,lh=renderer.getLineHeight(UI_12_FONT_ID),small=renderer.getLineHeight(UI_10_FONT_ID);
  int y=safe.y+m.topPadding+m.headerHeight+8;const int end=safe.y+safe.height-small-12;
  GUI.drawHeader(renderer,UITheme::getInstance().getHeaderRect(renderer,true),personal::packName(pack_),nullptr,false);
  if(error_){UITheme::drawCenteredWrappedText(renderer,Rect{x,y,w,3*lh},UI_12_FONT_ID,loc("ไม่พบข้อมูลหรือไฟล์ไม่ถูกต้อง","Content missing or invalid"),3);y+=3*lh+8;
    const auto path=std::string("/content/")+personal::packFolder(pack_)+"/index.txt";
    UITheme::drawCenteredWrappedText(renderer,Rect{x,y,w,3*small},UI_10_FONT_ID,path.c_str(),3);
    y+=3*small+8;UITheme::drawCenteredWrappedText(renderer,Rect{x,y,w,2*small},UI_10_FONT_ID,loc("OK ลองใหม่ | Back กลับ","OK retry | Back return"),2);
  }else if(reading_){
    UITheme::drawCenteredWrappedText(renderer,Rect{x,y,w,2*lh},UI_12_FONT_ID,title_.c_str(),2);y+=2*lh+8;
    renderer.drawLine(x,y,x+w,y,true);y+=10;
    if(pack_==personal::Pack::Tarot&&end-y>=4*lh+100){const int h=std::min(150,(end-y)/3);if(tarotArt::draw(renderer,id_,x,y,w,h))y+=h+8;}
    const int line=lh+5,per=std::max(1,(end-y)/line);
    const auto lines=renderer.wrappedText(UI_12_FONT_ID,text_.c_str(),w,512);
    pages_=std::max(1,(static_cast<int>(lines.size())+per-1)/per);page_=std::clamp(page_,0,pages_-1);
    for(int i=page_*per;i<static_cast<int>(lines.size())&&i<(page_+1)*per&&y+lh<=end;++i,y+=line)renderer.drawText(UI_12_FONT_ID,x,y,lines[i].c_str());
    char pos[32];snprintf(pos,sizeof(pos),"%d / %d",page_+1,pages_);renderer.drawCenteredText(UI_10_FONT_ID,end+3,pos);
  }else{
    const auto rows=pocketCarousel::Rows::make(end-y,count_,selected_,64,2*lh+8);
    if(rows.count>0&&(windowFirst_!=rows.first||static_cast<int>(entries_.size())!=std::min(24,rows.count))){
      if(!personal::loadWindow(pack_,rows.first,std::min(24,rows.count),entries_)){
        error_=true;windowFirst_=-1;
        UITheme::drawCenteredWrappedText(renderer,Rect{x,y,w,3*lh},UI_12_FONT_ID,loc("อ่านข้อมูลไม่ได้ | OK ลองใหม่","Cannot read data | OK retry"),3);
        const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_SELECT),tr(STR_DIR_LEFT),tr(STR_DIR_RIGHT));
        GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);renderer.displayBuffer();return;
      }
      windowFirst_=rows.first;
    }
    for(int i=rows.first;i<rows.first+static_cast<int>(entries_.size());++i,y+=rows.height){
      companionMenu::textRow(renderer,x,y,w,rows.height,i==selected_,entries_[i-windowFirst_].label.c_str());
    }
    const auto pos=std::to_string(selected_+1)+"/"+std::to_string(count_)+(count_>10?loc(" | กดซ้ายขวาค้าง ข้าม 10"," | Hold L/R: jump 10"):"");
    UITheme::drawCenteredWrappedText(renderer,Rect{x,end+2,w,small+4},UI_10_FONT_ID,pos.c_str(),1);
  }
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),reading_&&!error_?"":tr(STR_SELECT),tr(STR_DIR_LEFT),tr(STR_DIR_RIGHT));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);renderer.displayBuffer();
}
