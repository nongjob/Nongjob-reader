#include "BibleNavigationActivity.h"
#include <HalStorage.h>
#include <I18n.h>
#include <Memory.h>
#include <algorithm>
#include "BibleSearchModel.h"
#include <Arduino.h>
#include <ArduinoJson.h>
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
  Activity::onEnter();error_=!loadBooks();
  if(error_)books_.clear();
  else if(testament_!=0)books_.erase(std::remove_if(books_.begin(),books_.end(),[this](const auto& b){return b.old!=(testament_==1);}),books_.end());
  if(resume_&&!error_)restorePosition();
  requestUpdate();
}
void BibleNavigationActivity::savePosition(){
  if(!positionDirty_||stage_!=3||books_.empty()||chapters_.empty()||book_<0||book_>=static_cast<int>(books_.size())||chapter_<0||chapter_>=static_cast<int>(chapters_.size())||verse_<0||verse_>=static_cast<int>(chapters_[chapter_].verses.size()))return;
  JsonDocument d;d["code"]=books_[book_].code;d["chapter"]=chapters_[chapter_].number;d["verse"]=chapters_[chapter_].verses[verse_];d["lang"]=language_;
  String raw;serializeJson(d,raw);
  if(Storage.ensureDirectoryExists("/.crosspoint")&&Storage.writeFile("/.crosspoint/bible-position.tmp",raw)&&Storage.replaceFile("/.crosspoint/bible-position.tmp","/.crosspoint/bible-position.json"))positionDirty_=false;
}
void BibleNavigationActivity::onExit(){savePosition();Activity::onExit();}
void BibleNavigationActivity::prepareForSleep(){savePosition();}
bool BibleNavigationActivity::restorePosition(){
  std::string raw;JsonDocument d;
  if(!Storage.readFileToString("BNV","/.crosspoint/bible-position.json",512,raw)||deserializeJson(d,raw))return false;
  const std::string code=d["code"]|"";
  const int ch=d["chapter"]|0,v=d["verse"]|0;
  for(size_t b=0;b<books_.size();++b)if(books_[b].code==code){
    book_=b;if(!loadChapters())break;
    for(size_t i=0;i<chapters_.size();++i)if(chapters_[i].number==ch){
      chapter_=i;const auto& list=chapters_[i].verses;
      const auto it=std::find(list.begin(),list.end(),v);
      if(it!=list.end()&&loadVerse(static_cast<int>(it-list.begin()))){
        stage_=3;language_=std::clamp(d["lang"]|0,0,2);positionDirty_=false;return true;
      }break;
    }break;
  }
  book_=chapter_=verse_=0;chapters_.clear();return false;
}
bool BibleNavigationActivity::loadVerse(int verse){
  if(verse<0||verse>=static_cast<int>(chapters_[chapter_].verses.size()))return false;
  const auto& ch=chapters_[chapter_];
  const auto path=std::string(ROOT)+"text/"+books_[book_].code+"/"+std::to_string(ch.number)+".txt";
  HalFile file;
  if(!Storage.openFileForRead("BNV",path.c_str(),file))return false;
  std::string line;line.reserve(512);
  int row=0;size_t total=0;bool over=false;
  while(total++<512*1024){
    const int c=file.read();
    if(c<0 || c=='\n'){
      if(row==verse){
        file.close();
        if(over||line.empty())return false;
        const auto v=bibleSearch::split(line);uint16_t n=0;
        if(!bibleNav::number(v.reference,300,n)||n!=ch.verses[verse]||v.thai.empty())return false;
        thai_=std::string(v.thai);english_=std::string(v.english);verse_=verse;page_=0;positionDirty_=true;return true;
      }
      if(c<0)break;
      ++row;line.clear();over=false;
    }else if(c!='\r'&&!over){
      if(line.size()>=bibleSearch::MAX_LINE)over=true;else line.push_back(static_cast<char>(c));
    }
    if((total&4095)==0)vTaskDelay(1);
  }
  file.close();return false;
}
void BibleNavigationActivity::moveVerse(int direction){
  if(direction>0&&page_+1<pageCount_){++page_;return;}
  if(direction<0&&page_>0){--page_;return;}
  const int next=verse_+direction;
  if(next>=0&&next<static_cast<int>(chapters_[chapter_].verses.size())){
    error_=!loadVerse(next);return;
  }
  const int oldChapter=chapter_;
  if(chapter_+direction<0||chapter_+direction>=static_cast<int>(chapters_.size()))return;
  chapter_+=direction;
  if(!loadVerse(direction>0?0:static_cast<int>(chapters_[chapter_].verses.size())-1)){chapter_=oldChapter;error_=true;}
  else error_=false;
}
void BibleNavigationActivity::loop(){
  using B=MappedInputManager::Button;
  RenderLock lock;
  if(stage_==3){
    if(mappedInput.wasReleased(B::Back)){savePosition();stage_=2;selected_=verse_;error_=false;requestUpdate();return;}
    if(mappedInput.wasReleased(B::Confirm)){language_=(language_+1)%3;page_=0;positionDirty_=true;}
    else if(mappedInput.wasReleased(B::Up)||mappedInput.wasReleased(B::Left))moveVerse(-1);
    else if(mappedInput.wasReleased(B::Down)||mappedInput.wasReleased(B::Right))moveVerse(1);
    else return;
    requestUpdate();return;
  }
  if(mappedInput.wasReleased(B::Back)){
    if(stage_==0){lock.unlock();finish();return;}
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
      if(!loadVerse(selected_)){error_=true;requestUpdate();return;}
      stage_=3;language_=I18N.getLanguage()==Language::TH?0:1;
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
  if(stage_==3){
    const auto safe=UITheme::getInstance().getScreenSafeArea(renderer,true);
    const int x=safe.x+14,width=safe.width-28,small=renderer.getLineHeight(UI_10_FONT_ID);
    const int line=renderer.getLineHeight(UI_12_FONT_ID)+6;
    const int bottom=safe.y+safe.height-8;
    int y=safe.y+10;
    const auto title=books_[book_].title+" "+std::to_string(chapters_[chapter_].number)+":"+std::to_string(chapters_[chapter_].verses[verse_]);
    UITheme::drawCenteredWrappedText(renderer,Rect{x,y,width,2*small},UI_10_FONT_ID,title.c_str(),2);
    y+=2*small+8;renderer.drawLine(x,y,x+width,y,1,true);y+=12;
    std::vector<std::string> lines;
    if(language_!=1)lines=renderer.wrappedText(UI_12_FONT_ID,thai_.c_str(),width,256);
    if(language_!=0){
      if(!lines.empty())lines.emplace_back("");
      auto en=renderer.wrappedText(UI_12_FONT_ID,english_.empty()?"[English unavailable]":english_.c_str(),width,256);
      lines.insert(lines.end(),en.begin(),en.end());
    }
    const int perPage=std::max(1,(bottom-y-small-4)/std::max(1,line));
    pageCount_=std::max(1,(static_cast<int>(lines.size())+perPage-1)/perPage);
    page_=std::clamp(page_,0,pageCount_-1);
    for(int i=page_*perPage;i<static_cast<int>(lines.size())&&i<(page_+1)*perPage&&y+line<=bottom-small;++i){
      renderer.drawText(UI_12_FONT_ID,x,y,lines[i].c_str());y+=line;
    }
    const std::string footer=std::string(language_==0?"TH":language_==1?"EN":"TH / EN")+"  |  "+std::to_string(page_+1)+"/"+std::to_string(pageCount_);
    UITheme::drawCenteredText(renderer,Rect{x,bottom-small,width,small},UI_10_FONT_ID,bottom-small,error_?tr(STR_BIBLE_EXPANSION_MISSING):footer.c_str());
    const auto hints=mappedInput.mapLabels(tr(STR_BACK),"TH/EN",tr(STR_DIR_UP),tr(STR_DIR_DOWN));
    GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);renderer.displayBuffer();return;
  }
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
