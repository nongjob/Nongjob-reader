#pragma once
class GfxRenderer;
namespace smartSleep {
// Called on the main task before sleep, with no scheduled wakeups.
bool beginWeatherRefresh();
void refreshWeather();
bool setLocation(const char* name,double lat,double lon);
void renderForecast(GfxRenderer& renderer,int top,int bottom);
void render(GfxRenderer& renderer);
}
