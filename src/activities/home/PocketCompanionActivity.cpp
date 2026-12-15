#include "PocketCompanionActivity.h"
#include "PersonalContent.h"
#include "CompanionMenuUi.h"
#include "DictionaryLookupActivity.h"
#include <Memory.h>
#include <Arduino.h>
#include <ArduinoJson.h>
#include <HalClock.h>
#include <HalStorage.h>
#include <I18n.h>
#include <esp_random.h>
#include <cstdio>
#include <ctime>
#include "activities/boot_sleep/SmartSleepDashboard.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include "sync/ReadingSessionLog.h"
#include "sync/ReadingStatsModel.h"
namespace {
constexpr char SCORES[]="/.crosspoint/pocket-scores.json";
constexpr char TMP[]="/.crosspoint/pocket-scores.tmp";
constexpr char GOAL[]="/.crosspoint/reading-goal-v1.json";
constexpr char GOAL_TMP[]="/.crosspoint/reading-goal-v1.tmp";
struct Place {const char* name;double lat,lon;};
constexpr Place places[]={{"Bangkok",13.7563,100.5018},{"Chiang Mai",18.7883,98.9853},{"Sydney",-33.8688,151.2093},{"Melbourne",-37.8136,144.9631},{"Canberra",-35.2809,149.1300},{"Yass",-34.8400,148.9100}};
constexpr int placeCount=sizeof(places)/sizeof(places[0]);
}
void PocketCompanionActivity::loadScores(){
  std::string raw;JsonDocument d;
  if(!Storage.readFileToString("PKT",SCORES,2048,raw)||deserializeJson(d,raw))return;
  for(int i=0;i<3;++i) wins[i]=std::min<uint32_t>(d["wins"][i]|0u,999999u);
  if(d["version"]!=1&&d["version"]!=2&&d["version"]!=3)return;
  auto readArray=[](JsonArrayConst data,auto& target){
    if(data.size()!=target.size())return false;
    for(size_t i=0;i<target.size();++i){if(!data[i].is<uint8_t>())return false;target[i]=data[i].as<uint8_t>();}
    return true;
  };
  if(readArray(d["ox"].as<JsonArrayConst>(),ox.cells)&&ox.valid())oxReady=true;
  std::array<uint8_t,52> deck{};
  std::array<uint8_t,52> suits{};
  const int version=d["version"]|0;
  if(readArray(d["deck"].as<JsonArrayConst>(),deck)){
    if(version==3&&readArray(d["suits"].as<JsonArrayConst>(),suits)){
      const auto log=d["actions"].as<JsonArrayConst>();
      std::array<uint8_t,56> actions{};
      bool valid=d["actions"].is<JsonArray>()&&log.size()<=actions.size();
      for(size_t i=0;valid&&i<log.size();++i){
        if(!log[i].is<uint8_t>())valid=false;else actions[i]=log[i].as<uint8_t>();
      }
      if(valid)bjReady=blackjack.restoreActions(deck,suits,actions.data(),log.size());
    }else if(version<3&&d["hits"].is<uint8_t>()&&d["stood"].is<bool>()&&
      (version==1||readArray(d["suits"].as<JsonArrayConst>(),suits)))
      bjReady=blackjack.restore(deck,d["hits"].as<uint8_t>(),d["stood"].as<bool>(),version==2?&suits:nullptr);
  }
  std::array<uint8_t,81> cells{};
  if(readArray(d["sudoku"].as<JsonArrayConst>(),cells)&&d["variant"].is<uint8_t>())
    sudokuReady=sudoku.restore(d["variant"].as<uint8_t>(),cells);
}
void PocketCompanionActivity::saveScores(){
  JsonDocument d;d["version"]=3;for(auto n:wins)d["wins"].add(n);
  if(oxReady)for(auto c:ox.cells)d["ox"].add(c);
  if(bjReady){for(auto c:blackjack.deck)d["deck"].add(c);for(auto c:blackjack.suits)d["suits"].add(c);auto log=d["actions"].to<JsonArray>();for(int i=0;i<blackjack.actionCount;++i)log.add(blackjack.actions[i]);}
  if(sudokuReady){d["variant"]=sudoku.variant;for(auto c:sudoku.cells)d["sudoku"].add(c);}
  String raw;serializeJson(d,raw);
  saved=Storage.ensureDirectoryExists("/.crosspoint")&&Storage.writeFile(TMP,raw)&&Storage.replaceFile(TMP,SCORES);
}
void PocketCompanionActivity::loadGoal(){
  std::string raw;JsonDocument d;
  if(Storage.readFileToString("PKT",GOAL,128,raw)&&!deserializeJson(d,raw))
    dailyGoal=readingStats::validGoal(d["minutes"]|readingStats::defaultGoal);
}
void PocketCompanionActivity::cycleGoal(){
  const int next=readingStats::nextGoal(dailyGoal);
  JsonDocument d;d["minutes"]=next;String raw;serializeJson(d,raw);
  saved=Storage.ensureDirectoryExists("/.crosspoint")&&Storage.writeFile(GOAL_TMP,raw)&&Storage.replaceFile(GOAL_TMP,GOAL);
  if(saved)dailyGoal=next;
}
void PocketCompanionActivity::recordWin(int i){if(wins[i]<999999)++wins[i];}
void PocketCompanionActivity::onEnter(){
  Activity::onEnter();menuTheme_=smartSleep::loadPreferences().menuTheme;loadScores();
  if(initial_>=1&&initial_<=3){const int target=initial_;initial_=0;enter(static_cast<View>(target));}
  else if(initial_>=5&&initial_<=8){const int n=initial_;initial_=0;enter(n==5?View::OX:n==6?View::Blackjack:n==7?View::Sudoku:View::Location);}
  else requestUpdate();
}
void PocketCompanionActivity::enter(View v){
  view=v;cursor=0;
  if(v==View::Calendar||v==View::Stats){
    time_t now=time(nullptr),rtc;if(halClock.utcNow(rtc)&&rtc>=1704067200)now=rtc;
    tm local{};hasDate=now>=1704067200&&localtime_r(&now,&local);
    if(hasDate){todayYear=year=local.tm_year+1900;todayMonth=month=local.tm_mon+1;todayDay=local.tm_mday;}
    if(v==View::Stats){auto s=readingSessionLog::recentSummary(now);todaySeconds=s.todaySeconds;weekSeconds=s.weekSeconds;statsPartial=s.partial;streakDays=s.streakDays;finishedBooks=s.finishedBooks;loadGoal();}
  }
  if(v==View::OX&&!oxReady){ox={};oxReady=true;saveScores();}
  if(v==View::Blackjack&&!bjReady){blackjack.reset([](unsigned n){return esp_random()%n;});bjReady=true;if(blackjack.outcome==1)recordWin(1);saveScores();}
  if(v==View::Sudoku&&!sudokuReady){sudoku.reset(esp_random());sudokuReady=true;saveScores();}
  requestUpdate();
}
void PocketCompanionActivity::loop(){
  using B=MappedInputManager::Button;
  if(mappedInput.wasReleased(B::Back)){
    if(view==View::Menu||direct_){finish();return;}
    view=View::Menu;cursor=0;requestUpdate();return;
  }
  const bool left=mappedInput.wasReleased(B::Left),right=mappedInput.wasReleased(B::Right);
  const bool up=mappedInput.wasReleased(B::Up),down=mappedInput.wasReleased(B::Down);
  const bool ok=mappedInput.wasReleased(B::Confirm);
  if(!(left||right||up||down||ok))return;
  const int delta=(left||up)?-1:1;
  switch(view){
    case View::Menu:
      if(ok){
        if(!gamesOnly_&&selected==7){
          auto a=makeUniqueNoThrow<DictionaryLookupActivity>(renderer,mappedInput);
          if(a)startActivityForResult(std::move(a),nullptr);
          return;
        }
        constexpr View entries[]={View::Calendar,View::Weather,View::Stats,View::OX,View::Blackjack,View::Sudoku,View::Location};
        enter(entries[selected+(gamesOnly_?3:0)]);return;
      }
      {const int n=gamesOnly_?3:8;selected=(selected+n+delta)%n;}break;
    case View::Calendar:
      if(ok)be=!be;
      else if(hasDate){int next=year*12+month-1+delta;if(next>=2000*12&&next<2100*12){year=next/12;month=next%12+1;}}
      break;
    case View::Weather: if(ok)enter(View::Location);break;
    case View::Stats: if(ok&&hasDate)cycleGoal();break;
    case View::Location:
      if(ok){const auto& p=places[cursor];saved=smartSleep::setLocation(p.name,p.lat,p.lon);if(saved){view=View::Weather;cursor=0;}}
      else cursor=(cursor+placeCount+delta)%placeCount;
      break;
    case View::OX:
      if(ok){if(ox.outcome()){ox={};saveScores();}else if(ox.play(cursor,1)){ox.reply();if(ox.outcome()==1)recordWin(0);saveScores();}}
      else cursor=(cursor+9+(up?-3:down?3:delta))%9;
      break;
    case View::Blackjack:
      if(blackjack.outcome){if(ok){blackjack.reset([](unsigned n){return esp_random()%n;});if(blackjack.outcome==1)recordWin(1);saveScores();}}
      else {
        const bool changed=ok?blackjack.hit():(right||down)?blackjack.stand():(left||up)?blackjack.split():false;
        if(changed){if(blackjack.outcome==1)recordWin(1);saveScores();}
      }
      break;
    case View::Sudoku:
      if(ok){if(sudoku.solved()){sudoku.reset(esp_random());saveScores();}else if(sudoku.cycle(cursor)){if(sudoku.solved())recordWin(2);saveScores();}}
      else cursor=(cursor+81+(up?-9:down?9:delta))%81;
      break;
  }
  requestUpdate();
}
void PocketCompanionActivity::render(RenderLock&&){
  renderer.clearScreen();
  const auto& m=UITheme::getInstance().getMetrics();
  const auto content=UITheme::getInstance().getContentArea(renderer);
  const int w=renderer.getScreenWidth(),top=m.topPadding+m.headerHeight+m.verticalSpacing;
  const int bottom=renderer.getScreenHeight()-m.buttonHintsHeight-m.verticalSpacing;
  const int lh=renderer.getLineHeight(UI_10_FONT_ID);
  const char* labels[]={tr(STR_POCKET_CALENDAR),tr(STR_POCKET_WEATHER),tr(STR_POCKET_STATS),tr(STR_POCKET_OX),"Blackjack","Sudoku",tr(STR_POCKET_LOCATION),tr(STR_DICT_TRANSLATE)};
  const char* title=gamesOnly_?tr(STR_POCKET_GAMES):tr(STR_POCKET_HOME);
  if(view!=View::Menu){const int idx=view==View::Location?6:static_cast<int>(view)-1;title=labels[idx];}
  GUI.drawHeader(renderer,Rect{0,m.topPadding,w,m.headerHeight},title,nullptr,false);
  char buf[96];int y=top;
  auto center=[&](const char* s){if(y+lh<=bottom)renderer.drawCenteredText(UI_10_FONT_ID,y,s);y+=lh+4;};
  auto number=[&](int v,int x,int yy,int width){snprintf(buf,sizeof(buf),"%d",v);renderer.drawText(UI_10_FONT_ID,x+(width-renderer.getTextWidth(UI_10_FONT_ID,buf))/2,yy,buf);};
  if(view==View::Menu||view==View::Location){
    // Fixed-window list: all rows remain reachable on small screens.
    const int n=view==View::Menu?(gamesOnly_?3:8):placeCount,sel=view==View::Menu?selected:cursor;
    const bool custom=menuTheme_!=calmDashboard::MenuTheme::System;
    const int rh=custom?companionMenu::rowHeight(renderer,menuTheme_):lh+10;
    const int reserve=view==View::Location?2*(lh+4):0;
    const int rows=std::max(1,(bottom-top-reserve)/rh),start=std::max(0,std::min(sel-rows/2,n-rows));
    using Icon=companionMenu::Icon;
    constexpr Icon icons[]={Icon::Calendar,Icon::Weather,Icon::Stats,Icon::Game,Icon::Cards,Icon::Grid,Icon::Location,Icon::Search};
    for(int i=start;i<n&&i<start+rows&&y+rh<=bottom-reserve;++i){
      const bool active=i==sel;const int index=i+(gamesOnly_?3:0);
      const char* label=view==View::Menu?labels[index]:places[i].name;
      if(custom)companionMenu::row(renderer,content.x+12,y,content.width-24,rh,menuTheme_,active,label,view==View::Menu?icons[index]:Icon::Location);
      else{
        if(active)renderer.fillRect(content.x+4,y,content.width-8,lh+8,true);
        renderer.drawText(UI_10_FONT_ID,content.x+12,y+4,label,!active);
      }
      y+=rh;
    }
    if(view==View::Location){center(tr(STR_POCKET_LOCATION_HINT));if(!saved)center(tr(STR_POCKET_SAVE_ERROR));}
  } else if(view==View::Calendar){
    if(!hasDate)center(tr(STR_POCKET_SET_CLOCK));
    else {
      const bool th=I18N.getLanguage()==Language::TH;
      const char* enMonths[]={"January","February","March","April","May","June","July","August","September","October","November","December"};
      const char* thMonths[]={"มกราคม","กุมภาพันธ์","มีนาคม","เมษายน","พฤษภาคม","มิถุนายน","กรกฎาคม","สิงหาคม","กันยายน","ตุลาคม","พฤศจิกายน","ธันวาคม"};
      const int big=renderer.getLineHeight(UI_12_FONT_ID);
      snprintf(buf,sizeof(buf),"%s %d",th?thMonths[month-1]:enMonths[month-1],year+(be?543:0));
      UITheme::drawCenteredWrappedText(renderer,Rect{content.x+6,y,content.width-12,big+10},UI_12_FONT_ID,buf,1);
      y+=big+16;
      const auto prefs=smartSleep::loadPreferences();
      if(prefs.dualEra&&y+lh<bottom){snprintf(buf,sizeof(buf),"%d CE / %d BE",year,year+543);center(buf);}
      const int cell=std::min((content.width-20)/7,std::max(1,(bottom-y-lh-12)/7)),x=content.x+(content.width-cell*7)/2;
      const char* enDays[]={"Su","Mo","Tu","We","Th","Fr","Sa"};
      const char* thDays[]={"อา","จ","อ","พ","พฤ","ศ","ส"};
      for(int i=0;i<7;++i){
        const char* label=th?thDays[i]:enDays[i];
        renderer.drawText(UI_10_FONT_ID,x+i*cell+(cell-renderer.getTextWidth(UI_10_FONT_ID,label))/2,y,label);
      }
      y+=lh+8;renderer.drawLine(x,y,x+cell*7,y,1,true);y+=4;
      std::array<personal::Lunar,31> lunarMonth;
      const bool lunarReady=personal::loadLunarMonth(year,month,lunarMonth);
      for(int d=1;d<=pocket::daysInMonth(year,month);++d){
        const int pos=pocket::weekday(year,month,1)+d-1,xx=x+pos%7*cell,yy=y+pos/7*cell;
        const bool today=year==todayYear&&month==todayMonth&&d==todayDay;
        const int font=cell>=big+6?UI_12_FONT_ID:UI_10_FONT_ID;
        if(today&&cell>6)renderer.fillRoundedRect(xx+2,yy+2,cell-4,cell-4,4,Color::Black);
        snprintf(buf,sizeof(buf),"%d",d);
        renderer.drawText(font,xx+(cell-renderer.getTextWidth(font,buf))/2,yy+(cell-renderer.getLineHeight(font))/2,buf,!today);
        if(cell>=lh+8&&lunarReady&&lunarMonth[d-1].holy)renderer.fillRect(xx+cell-7,yy+3,3,3,!today);
      }
      y+=cell*6;
      if(y+lh<=bottom)center(lunarReady?(th?"จุด = วันพระ":"Dot = Uposatha"):(th?"ไม่มีข้อมูลจันทรคติ":"Lunar data unavailable"));
    }
  } else if(view==View::Weather){
    smartSleep::renderForecast(renderer,top,bottom);
  } else if(view==View::Stats){
    if(!hasDate)center(tr(STR_POCKET_SET_CLOCK));
    else {
      if(bottom-y>12*(lh+4)+90){companionMenu::bookBuddy(renderer,content.x+(content.width-72)/2,y,72);y+=78;}
      center(tr(STR_POCKET_TODAY));snprintf(buf,sizeof(buf),"%lu h %lu min",(unsigned long)(todaySeconds/3600),(unsigned long)(todaySeconds/60%60));center(buf);
      center(tr(STR_POCKET_WEEK));snprintf(buf,sizeof(buf),"%lu h %lu min",(unsigned long)(weekSeconds/3600),(unsigned long)(weekSeconds/60%60));center(buf);
      snprintf(buf,sizeof(buf),"%s: %u",tr(STR_READING_STREAK_RECENT),streakDays);center(buf);
      snprintf(buf,sizeof(buf),"%s: %u",tr(STR_READING_FINISHED_RECENT),finishedBooks);center(buf);
      snprintf(buf,sizeof(buf),"%s: %lu/%d min",tr(STR_READING_GOAL),(unsigned long)(todaySeconds/60),dailyGoal);center(buf);
      const int barWidth=std::max(1,content.width-40);
      if(y+10<=bottom){renderer.drawRect(content.x+20,y,barWidth,10);
        const int fill=std::min(barWidth-2,std::max(0,static_cast<int>((uint64_t(todaySeconds)*(barWidth-2))/(dailyGoal*60))));
        if(fill>0)renderer.fillRect(content.x+21,y+1,fill,8,true);y+=14;}
      if(statsPartial)center(tr(STR_POCKET_PARTIAL));}
  } else if(view==View::OX||view==View::Sudoku){
    const bool isOx=view==View::OX;const int n=isOx?3:9;
    snprintf(buf,sizeof(buf),"%s: %lu",tr(STR_POCKET_WINS),(unsigned long)wins[isOx?0:2]);center(buf);
    const int cell=std::max(1,std::min((content.width-10)/n,(bottom-y-2*lh-8)/n)),x=(w-n*cell)/2;
    for(int i=0;i<n*n;++i){int xx=x+i%n*cell,yy=y+i/n*cell;
      renderer.drawRect(xx,yy,cell,cell);
      if(i==cursor&&cell>4)renderer.drawRect(xx+2,yy+2,cell-4,cell-4);
      if(isOx){
        if(cell>=24){const int a=cell/4,b=cell-a;
          if(ox.cells[i]==1){renderer.drawLine(xx+a,yy+a,xx+b,yy+b,3,true);renderer.drawLine(xx+b,yy+a,xx+a,yy+b,3,true);}
          else if(ox.cells[i]==2)renderer.drawRoundedRect(xx+a,yy+a,b-a,b-a,3,std::max(1,(b-a)/2),true);
        }else{const char* s=ox.cells[i]==1?"X":ox.cells[i]==2?"O":"";renderer.drawText(UI_10_FONT_ID,xx+(cell-renderer.getTextWidth(UI_10_FONT_ID,s))/2,yy+(cell-lh)/2,s);}
      }
      else if(sudoku.cells[i]){number(sudoku.cells[i],xx,yy+(cell-lh)/2,cell);if(sudoku.fixed[i])renderer.fillRect(xx+3,yy+cell-3,std::max(1,cell-6),1);}
    }
    if(!isOx)for(int i=3;i<9;i+=3){renderer.drawLine(x+i*cell,y,x+i*cell,y+9*cell,2,true);renderer.drawLine(x,y+i*cell,x+9*cell,y+i*cell,2,true);}
    y+=n*cell+4;
    const int outcome=isOx?ox.outcome():(sudoku.solved()?1:0);
    center(outcome==1?tr(STR_POCKET_WIN):outcome==2?tr(STR_POCKET_LOSS):outcome==3?tr(STR_POCKET_DRAW):isOx?tr(STR_POCKET_PLAY):tr(STR_POCKET_CYCLE));
  } else if(view==View::Blackjack){
    snprintf(buf,sizeof(buf),"%s: %lu",tr(STR_POCKET_WINS),(unsigned long)wins[1]);center(buf);
    // Monochrome vector cards; no font-dependent suit glyphs or image assets.
    const int hands=blackjack.splitRound?3:2;
    const int cardH=std::max(24,std::min(100,(bottom-y-(hands+1)*(lh+4)-6*hands)/hands));
    const int cardW=std::max(20,std::min(72,cardH*3/4));
    const int available=std::max(1,content.width-16);
    auto hand=[&](bool house,unsigned which=0){
      const int n=house?blackjack.dealer.count:blackjack.hand(which).count;
      if(n<=0||y+cardH>bottom)return;
      const int step=n<=1?cardW:std::max(1,std::min(cardW+5,(available-cardW)/(n-1)));
      const int start=content.x+(content.width-cardW-(n-1)*step)/2;
      constexpr const char* ranks[]={"","A","2","3","4","5","6","7","8","9","10","J","Q","K"};
      constexpr uint8_t shapes[4][5]={{4,14,31,4,14},{10,31,31,14,4},{4,14,31,14,4},{4,14,31,14,14}};
      for(int i=0;i<n;++i){
        const int x=start+i*step;
        renderer.fillRect(x,y,cardW,cardH,false);
        renderer.drawRoundedRect(x,y,cardW,cardH,1,5,true);
        if(house&&i==1&&!blackjack.outcome){
          for(int yy=y+5;yy<y+cardH-4;yy+=6)
            for(int xx=x+5;xx<x+cardW-4;xx+=6)
              if(((xx-x+yy-y)/6)%2)renderer.fillRect(xx,yy,2,2,true);
          continue;
        }
        const int idx=blackjack.cardIndex(house,i,which);
        if(idx<0)continue;
        const auto rank=blackjack.deck[idx],suit=blackjack.suits[idx];
        if(rank<1||rank>13||suit>=4)continue;
        renderer.drawText(UI_10_FONT_ID,x+3,y+2,ranks[rank]);
        const int scale=std::max(1,std::min(4,(cardW-8)/5));
        const int sx=x+(cardW-5*scale)/2,sy=y+cardH-5*scale-4;
        for(int row=0;row<5;++row)for(int col=0;col<5;++col)
          if(shapes[suit][row]&(1u<<(4-col)))renderer.fillRect(sx+col*scale,sy+row*scale,scale,scale,true);
      }
      y+=cardH+6;
    };
    if(blackjack.outcome)snprintf(buf,sizeof(buf),"%s: %u",tr(STR_POCKET_DEALER),blackjack.dealer.total);
    else snprintf(buf,sizeof(buf),"%s: ?",tr(STR_POCKET_DEALER));center(buf);
    hand(true);
    auto outcomeLabel=[](int n){return n==1?tr(STR_BJ_HAND_WIN):n==2?tr(STR_BJ_HAND_LOSS):n==3?tr(STR_BJ_HAND_DRAW):"";};
    for(unsigned which=0;which<(blackjack.splitRound?2u:1u);++which){
      if(blackjack.splitRound)
        snprintf(buf,sizeof(buf),"%s %u%s: %u %s",tr(STR_POCKET_PLAYER),which+1,
          !blackjack.outcome&&blackjack.active==which?" *":"",blackjack.hand(which).total,outcomeLabel(blackjack.results[which]));
      else snprintf(buf,sizeof(buf),"%s: %u",tr(STR_POCKET_PLAYER),blackjack.player.total);
      center(buf);hand(false,which);
    }
    center(blackjack.outcome==1?tr(STR_POCKET_WIN):blackjack.outcome==2?tr(STR_POCKET_LOSS):blackjack.outcome==3?tr(STR_POCKET_DRAW):blackjack.canSplit()?tr(STR_BJ_SPLIT_HINT):tr(STR_POCKET_BJ_HINT));
  }
  const char* confirm=view==View::Calendar?"BE/CE":view==View::Stats?tr(STR_READING_GOAL):view==View::Blackjack?(blackjack.outcome?tr(STR_POCKET_NEW):tr(STR_POCKET_HIT)):tr(STR_SELECT);
  if(!saved && view!=View::Location)renderer.drawCenteredText(UI_10_FONT_ID,bottom-renderer.getLineHeight(UI_10_FONT_ID),tr(STR_POCKET_SAVE_ERROR));
  const auto hints=mappedInput.mapLabels(tr(STR_BACK),confirm,view==View::Blackjack?(blackjack.canSplit()?tr(STR_BJ_SPLIT):""):tr(STR_DIR_LEFT),view==View::Blackjack?(blackjack.outcome?"":tr(STR_POCKET_STAND)):tr(STR_DIR_RIGHT));
  GUI.drawButtonHints(renderer,hints.btn1,hints.btn2,hints.btn3,hints.btn4);
  renderer.displayBuffer();
}
