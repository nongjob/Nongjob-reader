#pragma once
#include "activities/Activity.h"
#include "PocketModels.h"
#include "activities/boot_sleep/CalmDashboardModel.h"
#include <cstdint>
class PocketCompanionActivity final : public Activity {
  enum class View : uint8_t { Menu, Calendar, Weather, Stats, OX, Blackjack, Sudoku, Location };
  View view=View::Menu;
  bool gamesOnly_=false;
  calmDashboard::MenuTheme menuTheme_=calmDashboard::MenuTheme::System;
  int initial_=0;
  bool direct_=false;
  int selected=0,cursor=0,year=2026,month=1,todayYear=0,todayMonth=0,todayDay=0;
  bool hasDate=false,be=true,saved=true;
  pocket::OX ox;
  pocket::Blackjack blackjack;
  pocket::Sudoku sudoku;
  uint32_t wins[3]{};
  uint32_t todaySeconds=0,weekSeconds=0;
  bool statsPartial=false;
  unsigned streakDays=0,finishedBooks=0;
  int dailyGoal=30;
  void loadGoal();
  void cycleGoal();
  bool oxReady=false,bjReady=false,sudokuReady=false;
  void loadScores();
  void saveScores();
  void enter(View);
  void recordWin(int);
 public:
  // 0 = all, 1 = calendar, 2 = weather, 3 = reading stats, 4 = games.
  PocketCompanionActivity(GfxRenderer& r,MappedInputManager& i,int initial=0):Activity("PocketCompanion",r,i),gamesOnly_(initial==4),initial_(initial),direct_(initial>=1&&initial!=4){}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
};
