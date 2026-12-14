#pragma once

#include <cstdint>
#include <string>

#include "activities/Activity.h"

// Shared SD/built-in verse source for the reader and retained sleep dashboard.
class DailyVerseSource {
 protected:
  const char* sourcePath_="/bible.txt";
  uint32_t sdFileSize = 0;
  uint32_t currentOffset = 0;
  uint32_t nextOffset = 0;
  int builtinIndex = 0;
  bool usingSdFile = false;
  std::string currentRef;
  std::string currentText1;
  std::string currentText2;

  void initSource();
  void loadBuiltinVerse(int index);
  bool loadSdVerseAt(uint32_t offset, bool alignToNextLine);
  void loadSdPrevVerse();
  void loadSdRandomVerse();
  void parseLine(const std::string& line);
  void selectInitialVerse();

 public:
  void loadDaily() { initSource(); selectInitialVerse(); }
  const std::string& reference() const { return currentRef; }
  const std::string& thai() const { return currentText1; }
  const std::string& english() const { return currentText2; }
};

class DailyVerseActivity final : public Activity, private DailyVerseSource {
  int page_=0, pageCount_=1;
 public:
  explicit DailyVerseActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("DailyVerse", renderer, mappedInput) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
};
