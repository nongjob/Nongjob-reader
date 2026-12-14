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
constexpr char EXPANDED[]="/bible/kjv-v1/verses.txt";
constexpr size_t SCAN_BUDGET=64*1024;
constexpr char JOURNAL[]="/.crosspoint/bible-journal-v1.txt";
}
void BibleSearchActivity::onEnter(){
  Activity::onEnter();
  if(savedMode_&&!started_){started_=true;scanSaved();}
  requestUpdate();
}
void BibleSearchActivity::saveEntry(const std::string& note){
  // Append only. Never truncate or modify the source Bible.
  auto line=bibleJournal::encode(result_,note);
  saveStatus_=-1;
  if(!line.empty()&&Storage.ensureDirectoryExists("/.crosspoint")){
    line.insert(line.begin(),'\n');line+='\n';
    auto f=Storage.open(JOURNAL,O_RDWR|O_CREAT|O_APPEND);
    if(f){
      const bool written=f.write(line.data(),line.size())==line.size();
      f.flush();
      const bool closed=f.close();
      if(written&&closed)saveStatus_=1;
    }
  }
  actions_=false;requestUpdate();
}
void BibleSearchActivity::openNote(){
  auto keyboard=makeUniqueNoThrow<SearchKeyboardActivity>(renderer,mappedInput,tr(STR_BIBLE_NOTE),"",I18N.getLanguage()==Language::TH);
  if(!keyboard)return;
  startActivityForResult(std::move(keyboard),[this](const ActivityResult& r){
    if(r.isCancelled)return;
    const auto* value=std::get_if<KeyboardResult>(&r.data);
    if(value&&!bibleSearch::trim(value->text).empty())saveEntry(std::string(bibleSearch::trim(value->text)));
  });
}
void BibleSearchActivity::scanSaved(){
  result_.clear();note_.clear();
  if(!Storage.exists(JOURNAL)){state_=State::End;requestUpdate();return;}
  HalFile file;
  if(!Storage.openFileForRead("BSE",JOURNAL,file)){state_=State::Error;requestUpdate();return;}
  const size_t size=file.size();
  if(offset_>size||(fileSize_&&size<fileSize_)){offset_=0;journal_.reset();}
  fileSize_=size;
  if(!file.seek(offset_)){state_=State::Error;requestUpdate();return;}
  char block[512];
  const size_t end=offset_+std::min(SCAN_BUDGET,size-offset_);
  while(offset_<end){
    const size_t ask=std::min(sizeof(block),end-offset_);
    const int got=file.read(block,ask);
    if(got<=0||static_cast<size_t>(got)>ask){state_=State::Error;requestUpdate();return;}
    for(int i=0;i<got;++i){
      ++offset_;
      if(journal_.feed(block[i])){
        bibleJournal::Entry entry;
        if(bibleJournal::decode(journal_.line,entry)){
          result_=std::string(entry.verse);note_=std::string(entry.note);
          journal_.reset();state_=State::Found;requestUpdate();return;
        }
        journal_.reset();
      }
    }
  }
  state_=offset_>=size?State::End:State::More;
  requestUpdate();
}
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
  saveStatus_=0;
  if(!path_)path_=Storage.exists(GENERATED)?GENERATED:Storage.exists(EXPANDED)?EXPANDED:EXISTING;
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
  if(mappedInput.wasReleased(B::Back)){
    if(actions_){actions_=false;requestUpdate();return;}
    finish();return;
  }
  if(actions_){
    if(mappedInput.wasReleased(B::NavNext)){action_=(action_+1)%3;requestUpdate();}
    else if(mappedInput.wasReleased(B::NavPrevious)){action_=(action_+2)%3;requestUpdate();}
    else if(mappedInput.wasReleased(B::Confirm)){
      actions_=false;
      if(action_==0)openKeyboard();
      else if(action_==1)saveEntry("");
      else openNote();
      requestUpdate();
    }
    return;
  }
  if(mappedInput.wasReleased(B::Confirm)){
    if(savedMode_){offset_=0;journal_.reset();scanSaved();}
    else if(state_==State::Found){actions_=true;action_=0;requestUpdate();}
    else openKeyboard();
    return;
  }
  if(savedMode_&&mappedInput.wasReleased(B::NavNext)){scanSaved();return;}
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
  GUI.drawHeader(renderer,Rect{0,m.topPadding,w,m.headerHeight},savedMode_?tr(STR_BIBLE_SAVED):tr(STR_BIBLE_SEARCH),nullptr,false);
  auto draw=[&](const std::string& text,int maxLines){
    const int n=std::min(maxLines,std::max(0,(bottom-y)/lh));
    if(n<=0)return;
    for(const auto& line:renderer.wrappedText(UI_10_FONT_ID,text.c_str(),width,n)){if(y+lh>bottom)break;renderer.drawText(UI_10_FONT_ID,x,y,line.c_str());y+=lh;}
  };
  if(actions_){
    const char* labels[]={tr(STR_BIBLE_SEARCH),tr(STR_BIBLE_FAVORITE),tr(STR_BIBLE_NOTE)};
    for(int i=0;i<3;++i){
      if(y+lh+8>bottom)break;
      const bool active=i==action_;
      if(active)renderer.fillRect(x,y,width,lh+8,true);
      UITheme::drawCenteredWrappedText(renderer,Rect{x+4,y,width-8,lh+8},UI_10_FONT_ID,labels[i],1,!active);
      y+=lh+10;
    }
    const auto hints=mappedInput.mapLabels(tr(STR_BACK),tr(STR_SELECT),tr(STR_DIR_UP),tr(STR_DIR_DOWN));
    GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);
    renderer.displayBuffer();return;
  }
  if(!savedMode_){draw(query_,2);y+=lh/2;}
  if(state_==State::Found){
    const auto v=bibleSearch::split(result_);
    draw(std::string(v.reference),2);y+=lh/2;
    const auto body=english_?(v.english.empty()?v.thai:v.english):(v.thai.empty()?v.english:v.thai);
    draw(english_?"EN":"TH",1);
    // Render as a preview, not a full reader page. Existing EPUB reader
    // remains the route to untruncated chapters.
    if(savedMode_){
      draw(note_.empty()?tr(STR_BIBLE_FAVORITE):tr(STR_BIBLE_NOTE),1);
      if(!note_.empty())draw(note_,3);
    }
    const int bodyLine=renderer.getLineHeight(UI_12_FONT_ID)+3;
    const int maxBody=std::max(0,(bottom-y-lh)/std::max(1,bodyLine));
    if(maxBody>0){
      for(const auto& line:renderer.wrappedText(UI_12_FONT_ID,std::string(body).c_str(),width,maxBody)){
        renderer.drawText(UI_12_FONT_ID,x,y,line.c_str());y+=bodyLine;
      }
    }
    draw(saveStatus_==1?tr(STR_BIBLE_SAVE_OK):saveStatus_==-1?tr(STR_BIBLE_SAVE_FAILED):tr(STR_BIBLE_PREVIEW),1);
  }else{
    const char* msg=state_==State::More?tr(STR_BIBLE_MORE_SCAN):state_==State::End?tr(STR_BIBLE_END_SCAN):state_==State::Missing?tr(STR_BIBLE_SEARCH_MISSING):state_==State::Error?tr(STR_BIBLE_SEARCH_ERROR):tr(STR_BIBLE_ENTER_SEARCH);
    draw(savedMode_&&state_==State::End?tr(STR_BIBLE_SAVED_END):msg,5);
    if(fileSize_){char progress[32];snprintf(progress,sizeof(progress),"%u%%",static_cast<unsigned>((uint64_t(offset_)*100)/fileSize_));draw(progress,1);}
  }
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),savedMode_?tr(STR_BIBLE_RESTART):state_==State::Found?tr(STR_SELECT):tr(STR_BIBLE_SEARCH),state_==State::Found?"TH/EN":"",tr(STR_BIBLE_NEXT_MATCH));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);
  renderer.displayBuffer();
}
