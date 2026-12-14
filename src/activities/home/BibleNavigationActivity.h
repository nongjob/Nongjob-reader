#pragma once
#include "activities/Activity.h"
#include "BibleNavigationModel.h"
class BibleNavigationActivity final:public Activity{
  std::vector<bibleNav::Book> books_;
  std::vector<bibleNav::Chapter> chapters_;
  int stage_=0,selected_=0,book_=0,chapter_=0;
  bool error_=false;
  int testament_=0,verse_=0,language_=0,page_=0,pageCount_=1;
  std::string thai_,english_;
  bool loadVerse(int verse);
  void moveVerse(int direction);
  bool loadBooks();
  bool loadChapters();
 public:
  BibleNavigationActivity(GfxRenderer& r,MappedInputManager& i,int testament=0):Activity("BibleNavigation",r,i),testament_(testament){}
  void onEnter()override;
  void loop()override;
  void render(RenderLock&&)override;
};
