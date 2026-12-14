#pragma once
#include <I18n.h>
#include "activities/Activity.h"
#include "util/Dictionary.h"
#include "util/DictionaryRegistry.h"

class DictionaryLookupActivity final:public Activity{
  std::vector<DictionaryEntry> entries_;
  std::unique_ptr<Dictionary> dictionary_;
  std::string query_;
  int selected_=0;
  bool pending_=false,busy_=false;
  StrId message_=StrId::STR_SEARCH;
  void keyboard();
  void lookup();
 public:
  DictionaryLookupActivity(GfxRenderer& r,MappedInputManager& i):Activity("DictionaryLookup",r,i){}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
};
