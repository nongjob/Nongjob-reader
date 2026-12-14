#include "SearchKeyboardActivity.h"
#include "SearchKeyboardModel.h"
#include <I18n.h>
#include <Utf8.h>
#include <algorithm>
#include "activities/home/BibleSearchModel.h"
#include "components/UITheme.h"
#include "fontIds.h"

void SearchKeyboardActivity::onEnter(){Activity::onEnter();requestUpdate();}
void SearchKeyboardActivity::activate(){
  if(row_==0){
    switch(col_){
      case 0:setResult(ActivityResult(KeyboardResult{text_}));finish();return;
      case 1:thai_=!thai_;shift_=false;break;
      case 2:if(!text_.empty()){size_t i=text_.size()-1;while(i>0&&(static_cast<unsigned char>(text_[i])&0xc0)==0x80)--i;text_.resize(i);}break;
      case 3:if(text_.size()<bibleSearch::MAX_QUERY)text_+=' ';break;
      case 4:shift_=!shift_;break;
    }
  }else{
    const auto keys=searchKeys::keys(thai_,shift_,row_);
    if(col_>=0&&col_<static_cast<int>(keys.size())){
      uint32_t cp=keys[col_];if(!thai_&&shift_&&cp>='a'&&cp<='z')cp-=32;
      std::string key;utf8AppendCodepoint(cp,key);
      if(text_.size()+key.size()<=bibleSearch::MAX_QUERY)text_+=key;
    }
  }
  requestUpdate();
}
void SearchKeyboardActivity::loop(){
  using B=MappedInputManager::Button;
  if(mappedInput.wasLongPressed(B::Confirm,700)){setResult(ActivityResult(KeyboardResult{text_}));finish();return;}
  if(mappedInput.wasReleased(B::Back)){ActivityResult cancelled;cancelled.isCancelled=true;setResult(std::move(cancelled));finish();return;}
  if(mappedInput.wasReleased(B::Confirm)){activate();return;}
  int dy=0,dx=0;
  if(mappedInput.wasReleased(B::ScreenUp))dy=-1;
  else if(mappedInput.wasReleased(B::ScreenDown))dy=1;
  else if(mappedInput.wasReleased(B::ScreenLeft))dx=-1;
  else if(mappedInput.wasReleased(B::ScreenRight))dx=1;
  if(dy){const int n=searchKeys::size(thai_,shift_,row_);row_=(row_+searchKeys::rows+dy)%searchKeys::rows;
    col_=searchKeys::vertical(col_,n,searchKeys::size(thai_,shift_,row_));}
  else if(dx){col_+=dx;const int n=searchKeys::size(thai_,shift_,row_);
    if(col_<0){row_=(row_+searchKeys::rows-1)%searchKeys::rows;col_=searchKeys::size(thai_,shift_,row_)-1;}
    else if(col_>=n){row_=(row_+1)%searchKeys::rows;col_=0;}}
  else return;
  requestUpdate();
}
void SearchKeyboardActivity::render(RenderLock&&){
  renderer.clearScreen();
  const auto& m=UITheme::getInstance().getMetrics();
  const auto area=UITheme::getInstance().getContentArea(renderer);
  const int w=renderer.getScreenWidth(),lh=renderer.getLineHeight(UI_10_FONT_ID);
  const int top=m.topPadding+m.headerHeight+m.verticalSpacing;
  const int bottom=area.y+area.height-m.buttonHintsHeight-m.verticalSpacing;
  GUI.drawHeader(renderer,Rect{0,m.topPadding,w,m.headerHeight},title_.c_str(),nullptr,false);
  const int x=area.x+5,width=area.width-10;
  renderer.drawRect(x,top,width,2*lh+12);
  // Show the tail so new characters remain visible.
  std::string tail=text_;
  while(!tail.empty()&&renderer.getTextWidth(UI_10_FONT_ID,tail.c_str())>2*(width-12)){
    size_t n=1;while(n<tail.size()&&(static_cast<unsigned char>(tail[n])&0xc0)==0x80)++n;tail.erase(0,n);
  }
  int y=top+6;
  for(const auto& l:renderer.wrappedText(UI_10_FONT_ID,tail.c_str(),width-12,2)){
    renderer.drawText(UI_10_FONT_ID,x+6,y,l.c_str());y+=lh;
  }
  y=top+2*lh+18;
  const int ch=std::max(1,std::min(62,(bottom-y)/searchKeys::rows));
  for(int row=0;row<searchKeys::rows;++row){
    const int n=searchKeys::size(thai_,shift_,row),cw=width/n;
    const int start=x+(width-n*cw)/2;
    const char* actions[]={"OK",thai_?"EN":"TH","DEL","SP",shift_?"abc":"SHIFT"};
    for(int col=0;col<n;++col){
      const int xx=start+col*cw,yy=y+row*ch;
      if(ch<4||cw<4)continue;
      const bool active=row==row_&&col==col_;
      if(active)renderer.fillRect(xx,yy,cw-2,ch-2,true);else renderer.drawRect(xx,yy,cw-2,ch-2);
      std::string label;
      if(row==0)label=actions[col];
      else {uint32_t cp=searchKeys::keys(thai_,shift_,row)[col];
        if(!thai_&&shift_&&cp>='a'&&cp<='z')cp-=32;
        if(utf8IsCombiningMark(cp))utf8AppendCodepoint(0x0E01,label);
        utf8AppendCodepoint(cp,label);}
      const int font=UI_10_FONT_ID;
      UITheme::drawCenteredWrappedText(renderer,Rect{xx+1,yy+1,cw-4,ch-4},font,label.c_str(),1,!active);
    }
  }
  const auto hints=mappedInput.mapDirectionalLabels(tr(STR_BACK),tr(STR_SELECT),tr(STR_DIR_LEFT),tr(STR_DIR_RIGHT),tr(STR_DIR_UP),tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);
  renderer.displayBuffer();
}
