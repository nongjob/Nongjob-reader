#include "SmartSleepDashboard.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <GfxRenderer.h>
#include <HalClock.h>
#include <HalPowerManager.h>
#include <HalStorage.h>
#include <WiFi.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <string>

#include "CrossPointSettings.h"
#include "activities/home/DailyVerseActivity.h"
#include "fontIds.h"
#include "network/HttpDownloader.h"

namespace smartSleep {
namespace {
constexpr char CONFIG[] = "/weather.json";
constexpr char CACHE[] = "/.crosspoint/dashboard-weather.json";
constexpr char ATTEMPT[] = "/.crosspoint/dashboard-weather-attempt.json";
constexpr long REFRESH_SECONDS = 3 * 3600;
constexpr long RETRY_SECONDS = 30 * 60;
constexpr time_t MIN_DATE = 1704067200;
constexpr size_t MAX_BODY = 4096;

struct Location {
  double lat = 0;
  double lon = 0;
  std::string name;
};
struct Forecast {
  std::string date;
  float high = 0, low = 0;
  int rain = 0, code = 0;
};
struct Weather {
  time_t fetched = 0;
  float temp = 0;
  int code = 0;
  Forecast days[7];
  int count = 0;
};

time_t utcNow() {
  time_t rtc;
  if (halClock.utcNow(rtc) && rtc >= MIN_DATE) return rtc;
  return time(nullptr);
}

bool readJson(const char* path, JsonDocument& doc) {
  std::string raw;
  return Storage.readFileToString("DASH", path, MAX_BODY, raw) &&
         !deserializeJson(doc, raw);
}

bool writeJson(const char* path, const JsonDocument& doc) {
  String raw;
  serializeJson(doc, raw);
  if (doc.overflowed() || raw.length() != measureJson(doc) || raw.length() > MAX_BODY) return false;
  const std::string tmp = std::string(path) + ".tmp";
  if (!Storage.ensureDirectoryExists("/.crosspoint") || !Storage.writeFile(tmp.c_str(), raw)) return false;
  if (Storage.replaceFile(tmp.c_str(), path)) return true;
  Storage.remove(tmp.c_str());
  return false;
}

bool location(Location& loc) {
  JsonDocument doc;
  if (!readJson(CONFIG, doc) || !doc["latitude"].is<double>() || !doc["longitude"].is<double>()) return false;
  loc.lat = doc["latitude"].as<double>();
  loc.lon = doc["longitude"].as<double>();
  if (!std::isfinite(loc.lat) || !std::isfinite(loc.lon) || std::abs(loc.lat) > 90 || std::abs(loc.lon) > 180) return false;
  loc.name = doc["name"] | "Weather";
  if (loc.name.size() > 100) loc.name = "Weather";
  return true;
}

bool matches(const JsonDocument& doc, const Location& loc) {
  return doc["lat"].is<double>() && doc["lon"].is<double>() &&
         std::abs(doc["lat"].as<double>() - loc.lat) < 0.0001 &&
         std::abs(doc["lon"].as<double>() - loc.lon) < 0.0001;
}

bool parseWeather(JsonVariantConst data, Weather& out) {
  const auto current = data["current"];
  const auto daily = data["daily"];
  if (!current["temperature_2m"].is<float>() || !current["weather_code"].is<int>()) return false;
  out.temp = current["temperature_2m"].as<float>();
  out.code = current["weather_code"].as<int>();
  if (!std::isfinite(out.temp) || std::abs(out.temp) > 100 || out.code < 0 || out.code > 99) return false;
  out.count = 0;
  const int count = std::min(7, static_cast<int>(daily["time"].size()));
  if (count < 3) return false;
  for (int i = 0; i < count; ++i) {
    const char* date = daily["time"][i] | "";
    if (strlen(date) != 10 || !daily["temperature_2m_max"][i].is<float>() ||
        !daily["temperature_2m_min"][i].is<float>() || !daily["precipitation_probability_max"][i].is<int>() ||
        !daily["weather_code"][i].is<int>()) return false;
    auto& d = out.days[i];
    d.date = date;
    d.high = daily["temperature_2m_max"][i].as<float>();
    d.low = daily["temperature_2m_min"][i].as<float>();
    d.rain = daily["precipitation_probability_max"][i].as<int>();
    d.code = daily["weather_code"][i].as<int>();
    if (!std::isfinite(d.high) || !std::isfinite(d.low) || std::abs(d.high) > 100 ||
        std::abs(d.low) > 100 || d.low > d.high || d.rain < 0 || d.rain > 100 || d.code < 0 || d.code > 99) return false;
    ++out.count;
  }
  return true;
}

bool cached(const Location& loc, Weather& out) {
  JsonDocument doc;
  if (!readJson(CACHE, doc) || !matches(doc, loc)) return false;
  out.fetched = static_cast<time_t>(doc["fetched"].as<int64_t>());
  return out.fetched >= MIN_DATE && parseWeather(doc["data"].as<JsonVariantConst>(), out);
}

const char* description(int code) {
  if (code == 0) return "Clear";
  if (code <= 2) return "Partly cloudy";
  if (code == 3) return "Overcast";
  if (code <= 48) return "Fog";
  if (code <= 57) return "Drizzle";
  if (code <= 67) return "Rain";
  if (code <= 77) return "Snow";
  if (code <= 82) return "Showers";
  if (code <= 86) return "Snow showers";
  return "Thunderstorms";
}
}  // namespace

bool beginWeatherRefresh() {
  Location loc;
  if (!location(loc)) return false;
  const time_t now = utcNow();
  // Do not repeatedly wake the radio when there is no trustworthy clock.
  if (now < MIN_DATE) return false;
  Weather weather;
  if (cached(loc, weather) && now >= weather.fetched && now - weather.fetched < REFRESH_SECONDS) return false;
  JsonDocument previous;
  if (readJson(ATTEMPT, previous) && matches(previous, loc)) {
    const auto last = static_cast<time_t>(previous["at"].as<int64_t>());
    if (last >= MIN_DATE && now >= last && now - last < RETRY_SECONDS) return false;
  }
  JsonDocument attempt;
  attempt["lat"] = loc.lat;
  attempt["lon"] = loc.lon;
  attempt["at"] = static_cast<int64_t>(now);
  // If storage fails, don't cause unthrottled network attempts on every sleep.
  return writeJson(ATTEMPT, attempt);
}

void refreshWeather() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (ESP.getFreeHeap() < HttpDownloader::MIN_TLS_FREE_HEAP ||
      ESP.getMaxAllocHeap() < HttpDownloader::MIN_TLS_MAX_ALLOC) return;
  Location loc;
  if (!location(loc)) return;
  char url[512];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?latitude=%.5f&longitude=%.5f"
           "&current=temperature_2m,weather_code&daily=weather_code,temperature_2m_max,"
           "temperature_2m_min,precipitation_probability_max&timezone=auto&forecast_days=7",
           loc.lat, loc.lon);
  std::string raw;
  if (!HttpDownloader::fetchUrl(url, [&](const uint8_t* bytes, size_t n) {
        if (n > MAX_BODY - raw.size()) return false;
        raw.append(reinterpret_cast<const char*>(bytes), n);
        return true;
      })) return;
  JsonDocument data;
  Weather parsed;
  if (deserializeJson(data, raw) || !parseWeather(data.as<JsonVariantConst>(), parsed)) return;
  const time_t now = utcNow();
  if (now < MIN_DATE) return;
  JsonDocument doc;
  doc["lat"] = loc.lat;
  doc["lon"] = loc.lon;
  doc["fetched"] = static_cast<int64_t>(now);
  doc["data"].set(data.as<JsonVariantConst>());
  writeJson(CACHE, doc);
}

bool setLocation(const char* name,double lat,double lon) {
  JsonDocument doc;doc["name"]=name;doc["latitude"]=lat;doc["longitude"]=lon;
  return writeJson(CONFIG,doc);
}

void renderForecast(GfxRenderer& renderer,int top,int bottom) {
  Location loc; Weather w;
  const int line=renderer.getLineHeight(UI_10_FONT_ID);
  int y=top; char buf[100];
  auto center=[&](const char* text){if(y+line<=bottom)renderer.drawCenteredText(UI_10_FONT_ID,y,text);y+=line+4;};
  if(!location(loc)||!cached(loc,w)){center("No cached forecast");center("Select city; connect Wi-Fi");center("Forecast refreshes at sleep");return;}
  center(loc.name.c_str());
  snprintf(buf,sizeof(buf),"%.0f C | %s",w.temp,description(w.code));center(buf);
  for(int i=0;i<w.count;++i){const auto& d=w.days[i];snprintf(buf,sizeof(buf),"%s %.0f/%.0f C %d%%",d.date.c_str()+5,d.high,d.low,d.rain);center(buf);}
  const time_t now=utcNow();
  center(now<w.fetched||now-w.fetched>=REFRESH_SECONDS?"Cached | Open-Meteo":"Updated | Open-Meteo");
}
void render(GfxRenderer& renderer) {
  renderer.clearScreen();
  const int width = renderer.getScreenWidth();
  const int height = renderer.getScreenHeight();
  const int pad = 16;
  const int line = renderer.getLineHeight(UI_10_FONT_ID);
  const int bodyLine = renderer.getLineHeight(UI_12_FONT_ID);
  int y = pad;
  char buf[100];
  auto center = [&](int font, const char* text) {
    renderer.drawCenteredText(font, y, text);
    y += renderer.getLineHeight(font) + 3;
  };
  auto separator = [&]() {
    y += 5;
    renderer.fillRect(pad, y, width - 2 * pad, 1, true);
    y += 9;
  };
  uint16_t battery = 0;
  if (powerManager.readBatteryPercentage(battery))
    snprintf(buf, sizeof(buf), "NONGJOB   |   Battery %u%%", static_cast<unsigned>(battery));
  else
    snprintf(buf, sizeof(buf), "NONGJOB   |   Battery --");
  center(UI_10_FONT_ID, buf);
  time_t now = utcNow();
  struct tm local{};
  const bool valid = now >= MIN_DATE && localtime_r(&now, &local);
  if (valid) {
    if (SETTINGS.clockFormat == 1) strftime(buf, sizeof(buf), "%I:%M %p", &local);
    else strftime(buf, sizeof(buf), "%H:%M", &local);
    center(NOTOSANS_14_FONT_ID, buf);
    strftime(buf, sizeof(buf), "%A, %d %B %Y", &local);
    center(UI_12_FONT_ID, buf);
    const char* days[] = {"อาทิตย์","จันทร์","อังคาร","พุธ","พฤหัสบดี","ศุกร์","เสาร์"};
    const char* months[] = {"มกราคม","กุมภาพันธ์","มีนาคม","เมษายน","พฤษภาคม","มิถุนายน",
                            "กรกฎาคม","สิงหาคม","กันยายน","ตุลาคม","พฤศจิกายน","ธันวาคม"};
    snprintf(buf, sizeof(buf), "%s %d %s %d", days[local.tm_wday], local.tm_mday,
             months[local.tm_mon], local.tm_year + 2443);
    center(UI_10_FONT_ID, buf);
  } else {
    center(NOTOSANS_14_FONT_ID, "--:--");
    center(UI_10_FONT_ID, "Set date/time in Clock settings");
  }
  separator();
  Location loc;
  Weather w;
  if (location(loc) && cached(loc, w)) {
    auto names = renderer.wrappedText(UI_10_FONT_ID, loc.name.c_str(), width - 2 * pad, 1);
    for (const auto& name : names) center(UI_10_FONT_ID, name.c_str());
    snprintf(buf, sizeof(buf), "%.0f C  |  %s", w.temp, description(w.code));
    center(UI_12_FONT_ID, buf);
    for (int i = 0; i < std::min(3, w.count); ++i) {
      const auto& d = w.days[i];
      snprintf(buf, sizeof(buf), "%s   %.0f/%.0f C   %s   %d%%", d.date.c_str()+5,
               d.high, d.low, description(d.code), d.rain);
      center(UI_10_FONT_ID, buf);
    }
    struct tm updated{};
    localtime_r(&w.fetched, &updated);
    char stamp[32];
    strftime(stamp, sizeof(stamp), "%d %b %H:%M", &updated);
    const bool stale = !valid || now < w.fetched || now - w.fetched >= REFRESH_SECONDS;
    snprintf(buf, sizeof(buf), "%s%s | Open-Meteo", stale ? "Cached " : "Updated ", stamp);
    center(UI_10_FONT_ID, buf);
  } else {
    center(UI_12_FONT_ID, "Weather unavailable");
    center(UI_10_FONT_ID, Storage.exists(CONFIG) ? "Waiting for Wi-Fi / valid forecast" : "Configure /weather.json on SD");
  }
  separator();
  center(UI_10_FONT_ID, "DAILY BIBLE VERSE");
  DailyVerseSource source;
  source.loadDaily();
  const int endY = height - pad - line - 4;
  const auto drawWrapped = [&](int font, const std::string& text, int maxY) {
    if (text.empty()) return;
    const int lh = renderer.getLineHeight(font);
    const int maxLines = std::max(0, (maxY - y) / lh);
    if (maxLines == 0) return;
    auto lines = renderer.wrappedText(font, text.c_str(), width - 2 * pad, maxLines);
    for (const auto& s : lines) {
      if (y + lh > maxY) break;
      renderer.drawText(font, pad, y, s.c_str());
      y += lh;
    }
  };
  drawWrapped(UI_10_FONT_ID, source.reference(), endY);
  y += 4;
  // Keep space for both languages, even when an SD verse is unusually long.
  const int thaiEnd = source.english().empty() ? endY : y + std::max(0, (endY - y - 5) / 2);
  drawWrapped(UI_12_FONT_ID, source.thai(), thaiEnd);
  y += 5;
  drawWrapped(UI_10_FONT_ID, source.english(), endY);
  renderer.drawCenteredText(UI_10_FONT_ID, height - pad - line, "Snapshot at sleep");
}
}  // namespace smartSleep
