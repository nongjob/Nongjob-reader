#include "BibleSearchActivity.h"
#include <HalStorage.h>
#include <I18n.h>
#include <Memory.h>
#include <algorithm>
#include <cstdio>
#include "activities/util/SearchKeyboardActivity.h"
#include "components/UITheme.h"
#include "fontIds.h"
namespace {
constexpr char GENERATED[]="/bible/verses.txt";
constexpr char EXISTING[]="/bible.txt";
constexpr size_t SCAN_BUDGET=64*1024;
}
void BibleSearchActivity::onEnter(){Activity::onEnter();requestUpdate();}
void BibleSearchActivity::openKeyboard(){
  auto keyboard=makeUniqueNoThrow<SearchKeyboardActivity>(renderer,mappedInput,tr(STR_BIBLE_SEARCH),query_,I18N.getLanguage()==Language::TH);
  if(!keyboard)return;
  startActivityForResult(std::move(keyboard),[this](const ActivityResult& r){
    if(r.isCancelled)return;
    auto* value=std::get_if<KeyboardResult>(&r.data);
    if(!value)return;
    query_=std::string(bibleSearch::trim(value->text));scanner_.reset();result_.clear();offset_=0;fileSize_=0;path_=nullptr;english_=false;
    state_=State::Idle;
    if(!query_.empty())scan();else requestUpdate();
  });
}
void BibleSearchActivity::scan(){
  if(query_.empty())return;
  if(!path_)path_=Storage.exists(GENERATED)?GENERATED:EXISTING;
  HalFile file;
  if(!Storage.exists(path_)){state_=State::Missing;requestUpdate();return;}
  if(!Storage.openFileForRead("BSE",path_,file)){state_=State::Error;requestUpdate();return;}
  const size_t size=file.size();
  if((fileSize_&&fileSize_!=size)||offset_>size){offset_=0;scanner_.reset();}
  fileSize_=size;result_.clear();
  if(!file.seek(offset_)){state_=State::Error;requestUpdate();return;}
  char block[512];
  const size_t end=offset_+std::min(SCAN_BUDGET,size-offset_);
  while(offset_<end){
    const size_t ask=std::min(sizeof(block),end-offset_);
    const int got=file.read(block,ask);
    if(got<=0||static_cast<size_t>(got)>ask){state_=State::Error;requestUpdate();return;}
    for(int i=0;i<got;++i){
      ++offset_;
      if(scanner_.feed(block[i],query_)){
        result_=std::move(scanner_.line);scanner_.reset();state_=State::Found;requestUpdate();return;
      }
    }
  }
  if(offset_>=size){
    if(scanner_.finish(query_)){result_=std::move(scanner_.line);state_=State::Found;}
    else state_=State::End;
    scanner_.reset();
  }else state_=State::More;
  requestUpdate();
}
void BibleSearchActivity::loop(){
  using B=MappedInputManager::Button;
  if(mappedInput.wasReleased(B::Back)){finish();return;}
  if(mappedInput.wasReleased(B::Confirm)){openKeyboard();return;}
  if(mappedInput.wasReleased(B::NavNext)&&state_!=State::End&&!query_.empty()){scan();return;}
  if(mappedInput.wasReleased(B::NavPrevious)&&state_==State::Found){english_=!english_;requestUpdate();}
}
void BibleSearchActivity::render(RenderLock&&){
  renderer.clearScreen();
  const auto& m=UITheme::getInstance().getMetrics();
  const auto content=UITheme::getInstance().getContentArea(renderer);
  const int w=renderer.getScreenWidth(),x=content.x+8,width=content.width-16;
  const int lh=renderer.getLineHeight(UI_10_FONT_ID);
  int y=m.topPadding+m.headerHeight+m.verticalSpacing;
  const int bottom=renderer.getScreenHeight()-m.buttonHintsHeight-m.verticalSpacing;
  GUI.drawHeader(renderer,Rect{0,m.topPadding,w,m.headerHeight},tr(STR_BIBLE_SEARCH),nullptr,false);
  auto draw=[&](const std::string& text,int maxLines){
    const int n=std::min(maxLines,std::max(0,(bottom-y)/lh));
    if(n<=0)return;
    for(const auto& line:renderer.wrappedText(UI_10_FONT_ID,text.c_str(),width,n)){if(y+lh>bottom)break;renderer.drawText(UI_10_FONT_ID,x,y,line.c_str());y+=lh;}
  };
  draw(query_,2);y+=lh/2;
  if(state_==State::Found){
    const auto v=bibleSearch::split(result_);
    draw(std::string(v.reference),2);y+=lh/2;
    const auto body=english_?(v.english.empty()?v.thai:v.english):(v.thai.empty()?v.english:v.thai);
    draw(english_?"EN":"TH",1);
    // Render as a preview, not a full reader page. Existing EPUB reader
    // remains the route to untruncated chapters.
    draw(std::string(body),std::max(0,(bottom-y)/lh-1));
    draw(tr(STR_BIBLE_PREVIEW),1);
  }else{
    const char* msg=state_==State::More?tr(STR_BIBLE_MORE_SCAN):state_==State::End?tr(STR_BIBLE_END_SCAN):state_==State::Missing?tr(STR_BIBLE_SEARCH_MISSING):state_==State::Error?tr(STR_BIBLE_SEARCH_ERROR):tr(STR_BIBLE_ENTER_SEARCH);
    draw(msg,5);
    if(fileSize_){char progress[32];snprintf(progress,sizeof(progress),"%u%%",static_cast<unsigned>((uint64_t(offset_)*100)/fileSize_));draw(progress,1);}
  }
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_BIBLE_SEARCH),state_==State::Found?"TH/EN":"",tr(STR_BIBLE_NEXT_MATCH));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);
  renderer.displayBuffer();
}
