#include "BibleHomeActivity.h"
#include "BibleSearchActivity.h"
#include "BiblePlanActivity.h"
#include "BibleNavigationActivity.h"
#include "CompanionMenuUi.h"
#include "PocketCarouselModel.h"
#include "activities/boot_sleep/SmartSleepDashboard.h"

#include <HalStorage.h>
#include <I18n.h>
#include <algorithm>
#include "components/UITheme.h"
#include "fontIds.h"

namespace {
constexpr const char* kPaths[] = {nullptr, "/bible/old.epub", "/bible/new.epub",
                                  "/bible/plan30.epub", "/bible/plan90.epub", "/bible/plan365.epub", nullptr, nullptr, nullptr, nullptr};
constexpr int kCount = sizeof(kPaths) / sizeof(kPaths[0]);
constexpr int menuCount=kCount+1;
}
void BibleHomeActivity::onEnter() {
  Activity::onEnter();
  menuTheme_=smartSleep::loadPreferences().menuTheme;
  requestUpdate();
}
void BibleHomeActivity::loop() {
  using Button = MappedInputManager::Button;
  if (mappedInput.wasReleased(Button::Back)) {
    onGoHome(HomeMenuItem::DAILY_VERSE);
    return;
  }
  if (mappedInput.wasReleased(Button::Up) || mappedInput.wasReleased(Button::Left)) {
    selected = (selected + menuCount - 1) % menuCount;
    missing = false;
    requestUpdate();
    return;
  }
  if (mappedInput.wasReleased(Button::Down) || mappedInput.wasReleased(Button::Right)) {
    selected = (selected + 1) % menuCount;
    missing = false;
    requestUpdate();
    return;
  }
  if (!mappedInput.wasReleased(Button::Confirm)) return;
  if(selected==0){
    startActivityForResult(std::make_unique<BibleNavigationActivity>(renderer,mappedInput,0,true),nullptr);return;
  }
  const int action=selected-1;
  if (action == 0) {
    activityManager.goToDailyVerse();
    return;
  }
  if(action==kCount-1){
    startActivityForResult(std::make_unique<BibleNavigationActivity>(renderer,mappedInput),nullptr);return;
  }
  if (action == kCount-2) {
    startActivityForResult(std::make_unique<BiblePlanActivity>(renderer,mappedInput),nullptr);
    return;
  }
  if (action >= kCount-4) {
    startActivityForResult(std::make_unique<BibleSearchActivity>(renderer,mappedInput,action == kCount-3),nullptr);
    return;
  }
  if(action==1||action==2){
    startActivityForResult(std::make_unique<BibleNavigationActivity>(renderer,mappedInput,action),nullptr);return;
  }
  const char* expanded[]={nullptr,"/bible/kjv-v1/old.epub","/bible/kjv-v1/new.epub","/bible/kjv-v1/plan30.epub","/bible/kjv-v1/plan90.epub","/bible/kjv-v1/plan365.epub"};
  if(action>=1&&action<=5&&!Storage.exists(kPaths[action])&&Storage.exists(expanded[action])){
    activityManager.goToReader(expanded[action]);return;
  }
  if(action==1||action==2){
    if(!Storage.exists(kPaths[action])&&Storage.exists("/bible/full.epub")){
      activityManager.goToReader("/bible/full.epub");return;
    }
  }
  if (!Storage.exists(kPaths[action])) {
    missing = true;
    requestUpdate();
    return;
  }
  activityManager.goToReader(kPaths[action]);
}
void BibleHomeActivity::render(RenderLock&&) {
  renderer.clearScreen();
  const auto& m = UITheme::getInstance().getMetrics();
  const auto content = UITheme::getInstance().getContentArea(renderer);
  const int top = m.topPadding + m.headerHeight + m.verticalSpacing;
  const int bottom = renderer.getScreenHeight() - m.buttonHintsHeight - m.verticalSpacing;
  GUI.drawHeader(renderer, Rect{0, m.topPadding, renderer.getScreenWidth(), m.headerHeight},
                 tr(STR_BIBLE_HOME), nullptr, false);
  const char* labels[] = {I18N.getLanguage()==Language::TH?"อ่านพระคัมภีร์ต่อ":"Continue scripture",tr(STR_DAILY_VERSE),tr(STR_BIBLE_OLD),tr(STR_BIBLE_NEW),
                          tr(STR_BIBLE_PLAN30),tr(STR_BIBLE_PLAN90),tr(STR_BIBLE_PLAN365),tr(STR_BIBLE_SEARCH),tr(STR_BIBLE_SAVED),tr(STR_BIBLE_PLAN_TRACKER),tr(STR_BIBLE_NAV_BOOK)};
  const int rowHeight=std::max(40,renderer.getLineHeight(UI_12_FONT_ID)+12);
  const int end=bottom-2*renderer.getLineHeight(UI_10_FONT_ID);
  const auto rows=pocketCarousel::Rows::make(end-top,menuCount,selected,rowHeight,rowHeight);
  for(int i=rows.first;i<rows.first+rows.count;++i)
    companionMenu::textRow(renderer,content.x+12,top+(i-rows.first)*rows.height,content.width-24,rows.height,i==selected,labels[i],1);
  if (missing) {
    const auto lines = renderer.wrappedText(UI_10_FONT_ID, (selected==2||selected==3)?tr(STR_BIBLE_INSTALL_FULL):tr(STR_BIBLE_MISSING), content.width - 16, 2);
    int y = bottom - 2 * renderer.getLineHeight(UI_10_FONT_ID);
    for (const auto& line : lines) {
      renderer.drawCenteredText(UI_10_FONT_ID, y, line.c_str());
      y += renderer.getLineHeight(UI_10_FONT_ID);
    }
  }
  const auto hints = mappedInput.mapLabels(tr(STR_BACK), tr(STR_SELECT), tr(STR_DIR_UP), tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, hints.btn1, hints.btn2, hints.btn3, hints.btn4);
  renderer.displayBuffer();
}
