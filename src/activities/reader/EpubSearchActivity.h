#pragma once
#include "activities/Activity.h"
#include <Epub.h>
#include <array>
#include <memory>
#include <string>

class EpubSearchActivity final : public Activity {
  struct Hit { int spine=0; std::string anchor; std::string label; };
  static constexpr int MAX_RESULTS=24;
  std::shared_ptr<Epub> epub;
  std::string query;
  std::array<Hit,MAX_RESULTS> hits;
  int scanned=0,count=0,selected=0,skipped=0,total=0;
  bool ready=false,done=false,limited=false,keyboardOpened=false;
  void openKeyboard();
 public:
  EpubSearchActivity(GfxRenderer& r,MappedInputManager& i,std::shared_ptr<Epub> b)
      :Activity("EpubSearch",r,i),epub(std::move(b)){}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
};
