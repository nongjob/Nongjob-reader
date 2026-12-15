#include "BiblePlanActivity.h"
#include <Arduino.h>
#include <HalStorage.h>
#include <I18n.h>
#include <algorithm>
#include <cstdio>
#include "components/UITheme.h"
#include "fontIds.h"
#include "util/BookProgress.h"
#include "CompanionMenuUi.h"

namespace {
constexpr const char* PATHS[]={"/.crosspoint/bible-plan30-days.txt","/.crosspoint/bible-plan90-days.txt","/.crosspoint/bible-plan365-days.txt"};
constexpr const char* BOOKS[]={"/bible/plan30.epub","/bible/plan90.epub","/bible/plan365.epub"};
constexpr const char* EXPANDED[]={"/bible/kjv-v1/plan30.epub","/bible/kjv-v1/plan90.epub","/bible/kjv-v1/plan365.epub"};
const char* bookPath(int p){return Storage.exists(BOOKS[p])?BOOKS[p]:EXPANDED[p];}
}
void BiblePlanActivity::onEnter(){Activity::onEnter();requestUpdate();}
void BiblePlanActivity::openPlan(){
  progress_=biblePlan::Progress(biblePlan::lengths[plan_]);
  readable_=true;failed_=false;
  if(Storage.exists(PATHS[plan_])){
    std::string raw;
    readable_=Storage.readFileToString("BPL",PATHS[plan_],365,raw)&&progress_.load(raw);
  }
  day_=progress_.next();
  epubPercent_=Storage.exists(bookPath(plan_))?loadBookProgress(bookPath(plan_)):-1;
  choosing_=false;requestUpdate();
}
void BiblePlanActivity::markDay(){
  if(!readable_||!Storage.exists(bookPath(plan_)))return;
  auto candidate=progress_;
  const bool undo=candidate.done(day_);
  if(!(undo?candidate.unmark(day_):candidate.mark(day_)))return;
  const std::string tmp=std::string(PATHS[plan_])+".tmp";
  const auto encoded=candidate.serialize();
  failed_=!(Storage.ensureDirectoryExists("/.crosspoint")&&
    Storage.writeFile(tmp.c_str(),String(encoded.c_str()))&&Storage.replaceFile(tmp.c_str(),PATHS[plan_]));
  if(!failed_){progress_=candidate;if(!undo)day_=progress_.next();}
  requestUpdate();
}
void BiblePlanActivity::loop(){
  using B=MappedInputManager::Button;
  if(mappedInput.wasReleased(B::Back)){
    if(choosing_){finish();return;}
    choosing_=true;requestUpdate();return;
  }
  if(mappedInput.wasLongPressed(B::Confirm,700)){
    const auto path=bookPath(plan_);
    if(Storage.exists(path)){onSelectBook(path);return;}
    failed_=true;requestUpdate();return;
  }
  if(mappedInput.wasReleased(B::Confirm)){
    if(choosing_)openPlan();else markDay();
    return;
  }
  int delta=0;
  if(mappedInput.wasReleased(B::NavPrevious))delta=-1;
  else if(mappedInput.wasReleased(B::NavNext))delta=1;
  if(!delta)return;
  if(choosing_)plan_=(plan_+3+delta)%3;
  else day_=(day_+progress_.days+delta)%progress_.days;
  requestUpdate();
}
void BiblePlanActivity::render(RenderLock&&){
  renderer.clearScreen();
  const auto& m=UITheme::getInstance().getMetrics();
  const auto area=UITheme::getInstance().getContentArea(renderer);
  const int lh=renderer.getLineHeight(UI_10_FONT_ID);
  int y=m.topPadding+m.headerHeight+m.verticalSpacing;
  const int bottom=renderer.getScreenHeight()-m.buttonHintsHeight-m.verticalSpacing;
  GUI.drawHeader(renderer,Rect{0,m.topPadding,renderer.getScreenWidth(),m.headerHeight},tr(STR_BIBLE_PLAN_TRACKER),nullptr,false);
  char buf[96];
  auto center=[&](const char* text){
    if(y+lh<=bottom)UITheme::drawCenteredWrappedText(renderer,Rect{area.x+6,y,area.width-12,lh},UI_10_FONT_ID,text,1);
    y+=lh+6;
  };
  if(choosing_){
    const char* labels[]={tr(STR_BIBLE_PLAN30),tr(STR_BIBLE_PLAN90),tr(STR_BIBLE_PLAN365)};
    const int rh=renderer.getLineHeight(UI_12_FONT_ID)*2+12;
    for(int i=0;i<3&&y+rh<=bottom;++i){
      companionMenu::textRow(renderer,area.x+10,y,area.width-20,rh,i==plan_,labels[i]);y+=rh;
    }
    if(failed_)center(tr(STR_BIBLE_MISSING));
  }else if(!readable_){
    center(tr(STR_BIBLE_PLAN_DATA_ERROR));
  }else{
    snprintf(buf,sizeof(buf),"%s: %d/%d",tr(STR_BIBLE_PLAN_DONE),progress_.count(),progress_.days);center(buf);
    if(epubPercent_>=0){snprintf(buf,sizeof(buf),"EPUB: %d%%",epubPercent_);center(buf);}
    center(tr(STR_BIBLE_PLAN_MANUAL));
    snprintf(buf,sizeof(buf),"%s %d / %d",tr(STR_BIBLE_PLAN_DAY),day_+1,progress_.days);center(buf);
    center(progress_.done(day_)?tr(STR_BIBLE_PLAN_MARKED):tr(STR_BIBLE_PLAN_UNMARKED));
    if(!Storage.exists(bookPath(plan_)))center(tr(STR_BIBLE_MISSING));
    if(failed_)center(tr(STR_BIBLE_SAVE_FAILED));
    const int width=area.width-40;
    if(width>2&&y+12<=bottom){
      renderer.drawRect(area.x+20,y,width,12);
      const int fill=(width-2)*progress_.count()/progress_.days;
      if(fill>0)renderer.fillRect(area.x+21,y+1,fill,10,true);
    }
  }
  center(I18N.getLanguage()==Language::TH?"กด OK ค้าง เพื่อเปิดหนังสือแผนอ่าน":"Hold OK to open plan book");
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),choosing_?tr(STR_SELECT):(progress_.done(day_)?tr(STR_SELECT):tr(STR_BIBLE_PLAN_MARK)),tr(STR_DIR_LEFT),tr(STR_DIR_RIGHT));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);
  renderer.displayBuffer();
}
