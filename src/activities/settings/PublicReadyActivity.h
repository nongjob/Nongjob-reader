#pragma once
#include "activities/Activity.h"
#include "PublicReadyModel.h"
#include <array>
namespace publicReady {
void markFreshInstall(bool fresh);
bool takeFreshInstall();
}
class PublicReadyActivity final:public Activity{
  enum class View{Menu,Profile,Health,Help,Recovery};
  View view_=View::Menu;
  bool first_=false,failed_=false,exported_=false,armed_=false;
  int selected_=0;
  calmDashboard::Preferences prefs_;
  std::array<int,static_cast<int>(personal::Pack::Count)> packStatus_{};
  unsigned heap_=0,minHeap_=0,largest_=0;
  uint64_t sdBytes_=0;
  bool clock_=false,settings_=false,lunar_=false,photo_=false;
  void snapshot();
  bool exportReport();
  void choose();
  void complete();
  void renderHealth();
 public:
  PublicReadyActivity(GfxRenderer& r,MappedInputManager& i,bool first=false):Activity("PublicReady",r,i),first_(first){}
  void onEnter()override;
  void loop()override;
  void render(RenderLock&&)override;
};
