#include "BibleNavigationActivity.h"
#include <HalStorage.h>
#include <I18n.h>
#include <Memory.h>
#include <algorithm>
#include "activities/reader/EpubReaderActivity.h"
#include "components/UITheme.h"
#include "fontIds.h"
namespace {
constexpr char ROOT[]="/bible/kjv-v1/";
constexpr char NAV[]="/bible/kjv-v1/nav/";
}
bool BibleNavigationActivity::loadBooks(){
  std::string raw;
  if(!Storage.readFileToString("BNV",(std::string(NAV)+"books.txt").c_str(),16384,raw))return false;
  books_.clear();bool header=false;
  return bibleNav::lines(raw,[&](std::string_view line){
    if(!header){header=line=="NJBIBLE1";return header;}
    bibleNav::Book b;if(books_.size()>=66||!bibleNav::book(line,b))return false;
    for(const auto& prior:books_)if(prior.code==b.code)return false;
    books_.push_back(std::move(b));return true;
  })&&header&&books_.size()==66;
}
bool BibleNavigationActivity::loadChapters(){
  std::string raw;chapters_.clear();
  const auto path=std::string(NAV)+books_[book_].code+".txt";
  if(!Storage.readFileToString("BNV",path.c_str(),32768,raw))return false;
  return bibleNav::lines(raw,[&](std::string_view line){
    bibleNav::Chapter c;
    if(chapters_.size()>=150||!bibleNav::chapter(line,c))return false;
    if(!chapters_.empty()&&(c.number<=chapters_.back().number||c.spine!=chapters_.back().spine+1))return false;
    chapters_.push_back(std::move(c));return true;
  })&&!chapters_.empty();
}
void BibleNavigationActivity::onEnter(){
  Activity::onEnter();error_=!loadBooks();if(error_)books_.clear();requestUpdate();
}
void BibleNavigationActivity::loop(){
  using B=MappedInputManager::Button;
  if(mappedInput.wasReleased(B::Back)){
    if(stage_==0){finish();return;}
    --stage_;selected_=stage_==0?book_:chapter_;error_=false;requestUpdate();return;
  }
  const int count=stage_==0?books_.size():stage_==1?chapters_.size():chapters_[chapter_].verses.size();
  if(count<=0)return;
  if(mappedInput.wasReleased(B::Confirm)){
    if(stage_==0){
      book_=selected_;
      if(!loadChapters()){error_=true;requestUpdate();return;}
      stage_=1;selected_=0;
    }else if(stage_==1){chapter_=selected_;stage_=2;selected_=0;}
    else{
      const auto path=std::string(ROOT)+(books_[book_].old?"old.epub":"new.epub");
      if(!Storage.exists(path.c_str())){error_=true;requestUpdate();return;}
      auto reader=makeUniqueNoThrow<EpubReaderActivity>(renderer,mappedInput,path,false);
      if(!reader){error_=true;requestUpdate();return;}
      reader->setInitialBibleJump(chapters_[chapter_].spine,chapters_[chapter_].verses[selected_]);
      activityManager.replaceActivity(std::move(reader));return;
    }
    error_=false;requestUpdate();return;
  }
  if(mappedInput.wasReleased(B::Up))selected_=(selected_+count-1)%count;
  else if(mappedInput.wasReleased(B::Down))selected_=(selected_+1)%count;
  else if(mappedInput.wasReleased(B::Left))selected_=std::max(0,selected_-10);
  else if(mappedInput.wasReleased(B::Right))selected_=std::min(count-1,selected_+10);
  else return;
  error_=false;requestUpdate();
}
void BibleNavigationActivity::render(RenderLock&&){
  renderer.clearScreen();
  const auto& m=UITheme::getInstance().getMetrics();const auto area=UITheme::getInstance().getContentArea(renderer);
  const int lh=renderer.getLineHeight(UI_10_FONT_ID),rh=renderer.getLineHeight(UI_12_FONT_ID)+14;
  const int top=m.topPadding+m.headerHeight+m.verticalSpacing,bottom=area.y+area.height-m.buttonHintsHeight-2*(lh+4);
  const std::string title=stage_==0?tr(STR_BIBLE_NAV_BOOK):stage_==1?books_[book_].title:books_[book_].title+" "+std::to_string(chapters_[chapter_].number);
  GUI.drawHeader(renderer,Rect{0,m.topPadding,renderer.getScreenWidth(),m.headerHeight},title.c_str(),nullptr,false);
  const int count=stage_==0?books_.size():stage_==1?chapters_.size():chapters_[chapter_].verses.size();
  const int rows=std::max(1,(bottom-top)/rh),first=std::max(0,std::min(selected_-rows/2,count-rows));
  for(int i=first;i<count&&i<first+rows;++i){
    std::string label=stage_==0?books_[i].title:stage_==1?std::string(tr(STR_BIBLE_NAV_CHAPTER))+" "+std::to_string(chapters_[i].number):
      std::string(tr(STR_BIBLE_NAV_VERSE))+" "+std::to_string(chapters_[chapter_].verses[i]);
    const int y=top+(i-first)*rh;const bool active=i==selected_;
    if(active)renderer.fillRect(area.x+6,y,area.width-12,rh-3,true);
    UITheme::drawCenteredWrappedText(renderer,Rect{area.x+12,y,area.width-24,rh-3},UI_12_FONT_ID,label.c_str(),1,!active);
  }
  if(error_)renderer.drawCenteredText(UI_10_FONT_ID,bottom+2,tr(STR_BIBLE_EXPANSION_MISSING));
  else if(count>0){const auto pos=std::to_string(selected_+1)+" / "+std::to_string(count);renderer.drawCenteredText(UI_10_FONT_ID,bottom+2,pos.c_str());}
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_SELECT),tr(STR_DIR_UP),tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);renderer.displayBuffer();
}
