#pragma once
#include "activities/Activity.h"
#include "BibleNavigationModel.h"
class BibleNavigationActivity final:public Activity{
  std::vector<bibleNav::Book> books_;
  std::vector<bibleNav::Chapter> chapters_;
  int stage_=0,selected_=0,book_=0,chapter_=0;
  bool error_=false;
  bool loadBooks();
  bool loadChapters();
 public:
  BibleNavigationActivity(GfxRenderer& r,MappedInputManager& i):Activity("BibleNavigation",r,i){}
  void onEnter()override;
  void loop()override;
  void render(RenderLock&&)override;
};
