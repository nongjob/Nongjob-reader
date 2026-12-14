#pragma once
#include "activities/Activity.h"
// Direct QWERTY/Thai keyboard: side buttons move rows, front buttons move keys.
class SearchKeyboardActivity final : public Activity {
  std::string title_, text_;
  bool thai_;
  int row_=1,col_=0;
  bool shift_=false;
  void activate();
 public:
  SearchKeyboardActivity(GfxRenderer& r,MappedInputManager& i,std::string title,std::string initial,bool thai)
      :Activity("SearchKeyboard",r,i),title_(std::move(title)),text_(std::move(initial)),thai_(thai){}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
};
