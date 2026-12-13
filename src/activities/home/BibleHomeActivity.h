#pragma once
#include "activities/Activity.h"

// Reuse the EPUB reader and the existing daily-verse source. No new text
// renderer, book-sized heap allocation, or background task.
class BibleHomeActivity final : public Activity {
  int selected = 0;
  bool missing = false;
 public:
  BibleHomeActivity(GfxRenderer& renderer, MappedInputManager& input)
      : Activity("BibleHome", renderer, input) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
};
