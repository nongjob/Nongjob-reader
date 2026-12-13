#pragma once
#include "activities/Activity.h"
// Small bilingual search-only keyboard. Linear selection works with the
// four-button X3, unlike a grid requiring four independent directions.
class SearchKeyboardActivity final : public Activity {
  std::string title_, text_;
  bool thai_;
  int selected_=0, row_=0;
  bool choosingKey_=false;
  int rowStart() const;
  int rowSize() const;
  void activate();
  int count() const;
  uint32_t codepoint(int index) const;
 public:
  SearchKeyboardActivity(GfxRenderer& r,MappedInputManager& i,std::string title,std::string initial,bool thai)
      :Activity("SearchKeyboard",r,i),title_(std::move(title)),text_(std::move(initial)),thai_(thai){}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
};
