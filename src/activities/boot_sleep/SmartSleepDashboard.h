#pragma once
#include <string>
#include "CalmDashboardModel.h"
class GfxRenderer;
namespace smartSleep {
struct HomeSnapshot {
  bool enabled=false;
  std::string verse, weather, reading;
};
calmDashboard::Preferences loadPreferences();
bool savePreferences(const calmDashboard::Preferences& prefs);
HomeSnapshot loadHomeSnapshot();
void renderHomeWidgets(GfxRenderer& renderer,const HomeSnapshot& data,int x,int y,int width,int height);
bool beginWeatherRefresh();
void refreshWeather();
bool setLocation(const char* name,double lat,double lon);
void renderForecast(GfxRenderer& renderer,int top,int bottom);
void render(GfxRenderer& renderer);
void renderPreview(GfxRenderer& renderer,const calmDashboard::Preferences& prefs);
}
