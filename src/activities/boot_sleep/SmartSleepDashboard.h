#pragma once
#include <string>
#include "CalmDashboardModel.h"
class GfxRenderer;
namespace smartSleep {
struct HomeSnapshot {
  bool enabled=false;
  calmDashboard::MenuTheme theme=calmDashboard::MenuTheme::System;
  std::string verse, weather, reading, clock, date;
};
calmDashboard::Preferences loadPreferences();
bool savePreferences(const calmDashboard::Preferences& prefs);
HomeSnapshot loadHomeSnapshot();
std::string cachedWeatherSummary();
void renderLargeClock(GfxRenderer& renderer,const char* text,int x,int y,int width,int height);
void renderHomeWidgets(GfxRenderer& renderer,const HomeSnapshot& data,int x,int y,int width,int height);
bool beginWeatherRefresh();
bool refreshWeather();
bool setLocation(const char* name,double lat,double lon);
void renderForecast(GfxRenderer& renderer,int top,int bottom);
void render(GfxRenderer& renderer);
void renderDailyVerseSleep(GfxRenderer& renderer);
void renderPreview(GfxRenderer& renderer,const calmDashboard::Preferences& prefs);
void renderScripturePreview(GfxRenderer& renderer,const calmDashboard::Preferences& prefs);
const char* sleepStyleName(personal::SleepStyle style);
const char* verseStyleName(personal::VerseStyle style);
}
