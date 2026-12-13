#pragma once
#include "activities/Activity.h"
#include "PocketModels.h"
#include <cstdint>
class PocketCompanionActivity final : public Activity {
  enum class View : uint8_t { Menu, Calendar, Weather, Stats, OX, Blackjack, Sudoku, Location };
  View view=View::Menu;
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
  PocketCompanionActivity(GfxRenderer& r,MappedInputManager& i):Activity("PocketCompanion",r,i){}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
};
