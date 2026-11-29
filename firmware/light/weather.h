#pragma once

#include <Arduino.h>

enum class Sky : uint8_t {
  Clear,
  Cloudy,
  Rain,
  Snow,
};

struct Weather {
  bool valid = false;
  Sky sky = Sky::Clear;
  float temperatureC = 0.0f;
  int weatherCode = -1;
  unsigned long fetchedAtMs = 0;
};

// Maps a WMO weather code (as used by Open-Meteo) to an animation category.
Sky skyFromWmoCode(int code);
const char *skyName(Sky sky);

// Starts a background task that keeps Wi-Fi connected and refreshes the
// weather periodically, so the animation loop never blocks on the network.
void startWeatherTask(const char *ssid, const char *password);

// Returns the latest weather, or an invalid Weather if none is available or
// the last successful fetch is too old.
Weather latestWeather();

enum class LinkStatus : uint8_t {
  Connecting,  // first connection attempt still in progress
  Failed,      // latest Wi-Fi connection or weather fetch failed
  Ok,          // latest weather fetch succeeded
};

LinkStatus linkStatus();
