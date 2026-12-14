#pragma once
#include "activities/Activity.h"
#include "PersonalContent.h"
class PersonalContentActivity final:public Activity{
  personal::Pack pack_;
  int count_=0,windowFirst_=-1;
  std::vector<personal::Entry> entries_;
  std::string title_,text_,id_;
  int selected_=0,page_=0,pages_=1;
  bool reading_=false,error_=false,daily_=false;
  bool open(int n);
 public:
  PersonalContentActivity(GfxRenderer& r,MappedInputManager& i,personal::Pack p,bool daily=false):Activity("ContentPack",r,i),pack_(p),daily_(daily){}
  void onEnter()override;
  void loop()override;
  void render(RenderLock&&)override;
};
