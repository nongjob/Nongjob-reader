#pragma once
#include "activities/Activity.h"
#include "BiblePlanModel.h"

class BiblePlanActivity final: public Activity {
  int plan_=0, day_=0;
  bool choosing_=true, readable_=true, failed_=false;
  biblePlan::Progress progress_;
  int epubPercent_=-1;
  void openPlan();
  void markDay();
 public:
  BiblePlanActivity(GfxRenderer& r,MappedInputManager& i):Activity("BiblePlan",r,i){}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
};
