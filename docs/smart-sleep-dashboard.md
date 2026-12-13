# Smart Sleep / Daily Dashboard

Select **Settings > Display > Sleep Screen > Daily Dashboard**. Turn off Quick Resume on Timeout if you want this dashboard after inactivity too. Other sleep modes are unchanged.

The existing Daily Verse screen and dashboard now share the same verse source and selection logic, including the existing /bible.txt SD file (reference | Thai | English) and built-in fallback. Both languages appear when present. Long text is limited to available display space. The clock uses the configured timezone and RTC, falling back to system time; sync time through the existing Clock settings before using weather. No periodic wakeups are added. The displayed clock is the time at sleep, not a live clock.

## Weather configuration

Create /weather.json at the SD root (example coordinates only, replace with your chosen location):
```json
{"name":"Bangkok","latitude":13.7563,"longitude":100.5018}
```

Save a Wi-Fi network in the reader. On entering dashboard sleep, it attempts an Open-Meteo refresh if data is at least 3 hours old and battery is at least 20%, using the existing sleep Wi-Fi policy. Failed attempts are throttled for 30 minutes. The clock must be valid; the existing NTP/RTC setting can sync it. No location is transmitted unless a coordinate file is configured. Forecast dates follow the configured weather location; the dashboard clock follows device timezone. The last successful response is retained in /.crosspoint/dashboard-weather.json with a timestamp and stale label. The existing network downloader is used (TLS transport currently follows the project's existing certificate-verification policy).

## On-device verification

- Compare Daily Verse on Home with dashboard for the same day.
- Test Thai marks, long verses, English-only input and missing SD source.
- Check date/year and 12/24-hour clock, including timezone/DST.
- Verify fresh cache, offline cache, missing/invalid config, low battery and retry throttle.
- Confirm quick resume, custom, blank, cover and transparent modes still work.
