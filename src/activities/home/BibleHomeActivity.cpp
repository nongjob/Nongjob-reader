#include "BibleHomeActivity.h"
#include "BibleSearchActivity.h"
#include "BiblePlanActivity.h"
#include "BibleNavigationActivity.h"
#include "CompanionMenuUi.h"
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
    selected = (selected + kCount - 1) % kCount;
    missing = false;
    requestUpdate();
    return;
  }
  if (mappedInput.wasReleased(Button::Down) || mappedInput.wasReleased(Button::Right)) {
    selected = (selected + 1) % kCount;
    missing = false;
    requestUpdate();
    return;
  }
  if (!mappedInput.wasReleased(Button::Confirm)) return;
  if (selected == 0) {
    activityManager.goToDailyVerse();
    return;
  }
  if(selected==kCount-1){
    startActivityForResult(std::make_unique<BibleNavigationActivity>(renderer,mappedInput),nullptr);return;
  }
  if (selected == kCount-2) {
    startActivityForResult(std::make_unique<BiblePlanActivity>(renderer,mappedInput),nullptr);
    return;
  }
  if (selected >= kCount-4) {
    startActivityForResult(std::make_unique<BibleSearchActivity>(renderer,mappedInput,selected == kCount-3),nullptr);
    return;
  }
  if(selected==1||selected==2){
    startActivityForResult(std::make_unique<BibleNavigationActivity>(renderer,mappedInput,selected),nullptr);return;
  }
  const char* expanded[]={nullptr,"/bible/kjv-v1/old.epub","/bible/kjv-v1/new.epub","/bible/kjv-v1/plan30.epub","/bible/kjv-v1/plan90.epub","/bible/kjv-v1/plan365.epub"};
  if(selected>=1&&selected<=5&&!Storage.exists(kPaths[selected])&&Storage.exists(expanded[selected])){
    activityManager.goToReader(expanded[selected]);return;
  }
  if(selected==1||selected==2){
    if(!Storage.exists(kPaths[selected])&&Storage.exists("/bible/full.epub")){
      activityManager.goToReader("/bible/full.epub");return;
    }
  }
  if (!Storage.exists(kPaths[selected])) {
    missing = true;
    requestUpdate();
    return;
  }
  activityManager.goToReader(kPaths[selected]);
}
void BibleHomeActivity::render(RenderLock&&) {
  renderer.clearScreen();
  const auto& m = UITheme::getInstance().getMetrics();
  const auto content = UITheme::getInstance().getContentArea(renderer);
  const int top = m.topPadding + m.headerHeight + m.verticalSpacing;
  const int bottom = renderer.getScreenHeight() - m.buttonHintsHeight - m.verticalSpacing;
  GUI.drawHeader(renderer, Rect{0, m.topPadding, renderer.getScreenWidth(), m.headerHeight},
                 tr(STR_BIBLE_HOME), nullptr, false);
  const char* labels[] = {tr(STR_DAILY_VERSE), tr(STR_BIBLE_OLD), tr(STR_BIBLE_NEW),
                          tr(STR_BIBLE_PLAN30), tr(STR_BIBLE_PLAN90), tr(STR_BIBLE_PLAN365), tr(STR_BIBLE_SEARCH), tr(STR_BIBLE_SAVED), tr(STR_BIBLE_PLAN_TRACKER),tr(STR_BIBLE_NAV_BOOK)};
  const bool custom=menuTheme_!=calmDashboard::MenuTheme::System;
  const int rowHeight=custom?companionMenu::rowHeight(renderer,menuTheme_):std::max(1,GUI.getMenuRowHeight(renderer)+m.menuSpacing);
  const int visible = std::max(1, std::min(kCount, (bottom-top-2*renderer.getLineHeight(UI_10_FONT_ID))/rowHeight));
  const int first = std::max(0,std::min(selected-visible/2,kCount-visible));
  if(custom){
    using Icon=companionMenu::Icon;
    constexpr Icon icons[]={Icon::Book,Icon::Book,Icon::Book,Icon::Calendar,Icon::Calendar,Icon::Calendar,Icon::Search,Icon::Bookmark,Icon::Stats,Icon::Book};
    for(int i=0;i<visible&&top+(i+1)*rowHeight<=bottom-2*renderer.getLineHeight(UI_10_FONT_ID);++i)
      companionMenu::row(renderer,content.x+12,top+i*rowHeight,content.width-24,rowHeight,menuTheme_,first+i==selected,labels[first+i],icons[first+i]);
  }else GUI.drawButtonMenu(renderer, Rect{content.x, top, content.width,
                     bottom - top - 2 * renderer.getLineHeight(UI_10_FONT_ID)},
                     visible, selected-first,
                     [&labels,first](int i) { return std::string(labels[first+i]); },
                     [](int) { return UIIcon::Book; });
  if (missing) {
    const auto lines = renderer.wrappedText(UI_10_FONT_ID, (selected==1||selected==2)?tr(STR_BIBLE_INSTALL_FULL):tr(STR_BIBLE_MISSING), content.width - 16, 2);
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
