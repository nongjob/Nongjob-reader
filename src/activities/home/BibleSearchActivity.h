#pragma once
#include "activities/Activity.h"
#include "BibleSearchModel.h"
class BibleSearchActivity final : public Activity {
  enum class State : uint8_t { Idle, More, Found, End, Error, Missing };
  State state_=State::Idle;
  std::string query_,result_;
  bibleSearch::Scanner scanner_;
  size_t offset_=0,fileSize_=0;
  const char* path_=nullptr;
  bool english_=false;
  void openKeyboard();
  void scan();
 public:
  BibleSearchActivity(GfxRenderer& r,MappedInputManager& i):Activity("BibleSearch",r,i){}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
};
