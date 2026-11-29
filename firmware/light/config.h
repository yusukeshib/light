#pragma once

#include <Arduino.h>

// Hardware
constexpr uint8_t kDataPin = D2;  // GPIO4 -> SN74AHCT125N 1A
constexpr uint16_t kPanelColumns = 17;
constexpr uint16_t kPanelRows = 7;
constexpr uint16_t kLedCount = kPanelColumns * kPanelRows;  // 119
// Out of 255. A full white frame at 32 is estimated at roughly 0.4 A at 12 V;
// raise it only after checking that wires and connectors stay cool.
constexpr uint8_t kBrightness = 32;
constexpr unsigned long kFrameIntervalMs = 20;

// Weather (Open-Meteo, no API key). New York City.
constexpr const char *kWeatherUrl =
    "https://api.open-meteo.com/v1/forecast"
    "?latitude=40.7128&longitude=-74.0060"
    "&current=temperature_2m,weather_code"
    "&timezone=America%2FNew_York";
constexpr unsigned long kWeatherRefreshMs = 15UL * 60UL * 1000UL;  // data updates every 15 min
constexpr unsigned long kWeatherRetryMs = 60UL * 1000UL;
// Stop showing weather that is older than this, so a long outage is visible.
constexpr unsigned long kWeatherMaxAgeMs = 3UL * 60UL * 60UL * 1000UL;
constexpr unsigned long kWifiConnectTimeoutMs = 20UL * 1000UL;

// Preview: cycle through every weather animation instead of fetching weather.
// Enable with `make upload PREVIEW=1`. Also used automatically when secrets.h
// is missing.
constexpr unsigned long kPreviewSceneMs = 10UL * 1000UL;
