#pragma once
class GfxRenderer;
namespace smartSleep {
// Called on the main task before sleep, with no scheduled wakeups.
bool beginWeatherRefresh();
void refreshWeather();
void render(GfxRenderer& renderer);
}
