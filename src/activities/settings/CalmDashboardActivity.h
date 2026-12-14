#pragma once
#include "activities/Activity.h"
#include "activities/boot_sleep/CalmDashboardModel.h"
class CalmDashboardActivity final:public Activity{
  calmDashboard::Preferences prefs_;
  int selected_=0,preset_=0;
  bool preview_=false,failed_=false,packPicker_=false,packPreview_=false;
  int pack_=0;
  bool studio_=false,studioPreview_=false;
  int studioIndex_=0;
  bool contentPicker_=false;
  int contentIndex_=0;
  std::array<int,static_cast<int>(personal::Pack::Count)> contentStatus_{};
  void renderContentPicker();
  void applyContentPack();
  void applyStudio();
  void renderStudioPicker();
  void applyPack();
  void renderPackPreview();
  void change();
 public:
  CalmDashboardActivity(GfxRenderer& r,MappedInputManager& i):Activity("CalmDashboard",r,i){}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
};
