#pragma once
#include "activities/Activity.h"
#include "BibleSearchModel.h"
#include "BibleJournalModel.h"
class BibleSearchActivity final : public Activity {
  enum class State : uint8_t { Idle, More, Found, End, Error, Missing };
  State state_=State::Idle;
  std::string query_,result_;
  bibleSearch::Scanner scanner_;
  size_t offset_=0,fileSize_=0;
  const char* path_=nullptr;
  bool english_=false;
  bool savedMode_=false, started_=false, actions_=false;
  int action_=0;
  int saveStatus_=0;
  std::string note_;
  bibleJournal::Scanner journal_;
  void saveEntry(const std::string& note);
  void openNote();
  void scanSaved();
  void openKeyboard();
  void scan();
 public:
  BibleSearchActivity(GfxRenderer& r,MappedInputManager& i,bool saved=false):Activity("BibleSearch",r,i),savedMode_(saved){}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
};
