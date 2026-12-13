#include "SearchKeyboardActivity.h"
#include <I18n.h>
#include <Utf8.h>
#include <algorithm>
#include "activities/home/BibleSearchModel.h"
#include "components/UITheme.h"
#include "fontIds.h"
namespace {
constexpr int COLS=6;
constexpr int ACTIONS=4; // OK, language, delete, space
constexpr char EN_KEYS[]="abcdefghijklmnopqrstuvwxyz0123456789:'-";
constexpr int THAI_BLOCK_COUNT=46+11+15+10; // consonants, vowels/signs, leading vowels/marks, Thai digits
}
int SearchKeyboardActivity::count() const {return ACTIONS+(thai_?THAI_BLOCK_COUNT:sizeof(EN_KEYS)-1);}
uint32_t SearchKeyboardActivity::codepoint(int index) const {
  int i=index-ACTIONS;
  if(i<0)return 0;
  if(!thai_)return static_cast<unsigned char>(EN_KEYS[i]);
  if(i<46)return 0x0E01+i;i-=46;
  if(i<11)return 0x0E30+i;i-=11;
  if(i<15)return 0x0E40+i;i-=15;
  return 0x0E50+i;
}
int SearchKeyboardActivity::rowStart() const {return row_==0?0:ACTIONS+(row_-1)*COLS;}
int SearchKeyboardActivity::rowSize() const {return row_==0?ACTIONS:std::min(COLS,count()-rowStart());}
void SearchKeyboardActivity::onEnter(){Activity::onEnter();requestUpdate();}
void SearchKeyboardActivity::activate(){
  if(selected_==0){setResult(ActivityResult(KeyboardResult{text_}));finish();return;}
  if(selected_==1){thai_=!thai_;selected_=0;row_=0;choosingKey_=false;}
  else if(selected_==2){if(!text_.empty()){size_t i=text_.size()-1;while(i>0&&(static_cast<unsigned char>(text_[i])&0xc0)==0x80)--i;text_.resize(i);}}
  else {
    std::string key;
    if(selected_==3)key=" ";else utf8AppendCodepoint(codepoint(selected_),key);
    if(text_.size()+key.size()<=bibleSearch::MAX_QUERY)text_+=key;
  }
  requestUpdate();
}
void SearchKeyboardActivity::loop(){
  using B=MappedInputManager::Button;
  if(mappedInput.wasReleased(B::Back)){
    if(choosingKey_){choosingKey_=false;requestUpdate();return;}
    ActivityResult cancelled;cancelled.isCancelled=true;setResult(std::move(cancelled));finish();return;
  }
  if(mappedInput.wasReleased(B::Confirm)){
    if(!choosingKey_){choosingKey_=true;selected_=rowStart();requestUpdate();}
    else activate();
    return;
  }
  int delta=0;
  if(mappedInput.wasReleased(B::NavPrevious))delta=-1;
  else if(mappedInput.wasReleased(B::NavNext))delta=1;
  if(!delta)return;
  if(choosingKey_){
    const int n=rowSize(),start=rowStart();
    selected_=start+(selected_-start+n+delta)%n;
  }else{
    const int rows=1+(count()-ACTIONS+COLS-1)/COLS;
    row_=(row_+rows+delta)%rows;selected_=rowStart();
  }
  requestUpdate();
}
void SearchKeyboardActivity::render(RenderLock&&){
  renderer.clearScreen();
  const auto& m=UITheme::getInstance().getMetrics();
  const auto content=UITheme::getInstance().getContentArea(renderer);
  const int w=renderer.getScreenWidth(),lh=renderer.getLineHeight(UI_10_FONT_ID);
  const int top=m.topPadding+m.headerHeight+m.verticalSpacing;
  const int bottom=renderer.getScreenHeight()-m.buttonHintsHeight-m.verticalSpacing;
  GUI.drawHeader(renderer,Rect{0,m.topPadding,w,m.headerHeight},title_.c_str(),nullptr,false);
  auto preview=renderer.wrappedText(UI_10_FONT_ID,text_.c_str(),content.width-12,2);
  int y=top;
  for(const auto& l:preview){renderer.drawText(UI_10_FONT_ID,content.x+6,y,l.c_str());y+=lh;}
  y=top+2*lh+6;
  renderer.drawCenteredText(UI_10_FONT_ID,y,choosingKey_?tr(STR_SEARCH_KEY_PICK):tr(STR_SEARCH_ROW_PICK));
  y+=lh+6;
  const int cw=(content.width-8)/COLS,ch=renderer.getLineHeight(UI_12_FONT_ID)+8;
  const int total=1+(count()-ACTIONS+COLS-1)/COLS;
  const int rows=std::max(1,(bottom-y)/ch),first=std::max(0,std::min(row_-rows/2,total-rows));
  for(int row=first;row<total&&row<first+rows;++row){
   const int start=row==0?0:ACTIONS+(row-1)*COLS;
   const int n=row==0?ACTIONS:std::min(COLS,count()-start);
   for(int col=0;col<n;++col){
    const int i=start+col;
    const int x=content.x+4+col*cw,yy=y+(row-first)*ch;
    std::string label;
    if(i==0)label="OK";else if(i==1)label=thai_?"EN":"TH";else if(i==2)label="DEL";else if(i==3)label="SP";
    else {
      const auto cp=codepoint(i);
      if(utf8IsCombiningMark(cp))utf8AppendCodepoint(0x0E01,label);
      utf8AppendCodepoint(cp,label);
    }
    const bool active=choosingKey_?i==selected_:row==row_;
    if(active)renderer.fillRect(x,yy,cw-2,ch-2,true);
    else renderer.drawRect(x,yy,cw-2,ch-2);
    const int font=row==0?UI_10_FONT_ID:UI_12_FONT_ID;
    renderer.drawText(font,x+(cw-renderer.getTextWidth(font,label.c_str()))/2,yy+3,label.c_str(),!active);
   }
  }
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_SELECT),tr(STR_DIR_LEFT),tr(STR_DIR_RIGHT));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);
  renderer.displayBuffer();
}
