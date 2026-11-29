#include "weather.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <WiFi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#include "config.h"

namespace {

SemaphoreHandle_t gMutex = nullptr;
Weather gWeather;
LinkStatus gStatus = LinkStatus::Connecting;
const char *gSsid = nullptr;
const char *gPassword = nullptr;

bool ensureWifi() {
  if (WiFi.status() == WL_CONNECTED) {
    return true;
  }
  Serial.printf("light: connecting to Wi-Fi \"%s\"\n", gSsid);
  WiFi.disconnect();
  WiFi.begin(gSsid, gPassword);
  const unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < kWifiConnectTimeoutMs) {
    vTaskDelay(pdMS_TO_TICKS(250));
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.printf("light: Wi-Fi connect failed (status %d)\n", static_cast<int>(WiFi.status()));
    return false;
  }
  Serial.printf("light: Wi-Fi connected, IP %s, RSSI %d dBm\n",
                WiFi.localIP().toString().c_str(), WiFi.RSSI());
  return true;
}

bool fetchWeather(Weather &out) {
  NetworkClientSecure client;
  client.useBuiltinCACertBundle();
  HTTPClient http;
  http.setTimeout(10000);
  if (!http.begin(client, kWeatherUrl)) {
    Serial.println("light: weather request setup failed");
    return false;
  }
  const int status = http.GET();
  if (status != HTTP_CODE_OK) {
    Serial.printf("light: weather HTTP error %d\n", status);
    http.end();
    return false;
  }
  const String body = http.getString();
  http.end();

  JsonDocument doc;
  const DeserializationError error = deserializeJson(doc, body);
  if (error) {
    Serial.printf("light: weather JSON error: %s\n", error.c_str());
    return false;
  }
  JsonObject current = doc["current"];
  if (!current["weather_code"].is<int>() || !current["temperature_2m"].is<float>()) {
    Serial.println("light: weather JSON missing fields");
    return false;
  }
  out.weatherCode = current["weather_code"].as<int>();
  out.temperatureC = current["temperature_2m"].as<float>();
  out.sky = skyFromWmoCode(out.weatherCode);
  out.fetchedAtMs = millis();
  out.valid = true;
  return true;
}

void weatherTask(void *) {
  for (;;) {
    unsigned long waitMs = kWeatherRetryMs;
    bool ok = false;
    if (ensureWifi()) {
      Weather fresh;
      if (fetchWeather(fresh)) {
        ok = true;
        xSemaphoreTake(gMutex, portMAX_DELAY);
        gWeather = fresh;
        xSemaphoreGive(gMutex);
        Serial.printf("light: weather %s (code %d), %.1f C\n", skyName(fresh.sky),
                      fresh.weatherCode, fresh.temperatureC);
        waitMs = kWeatherRefreshMs;
      }
    }
    xSemaphoreTake(gMutex, portMAX_DELAY);
    gStatus = ok ? LinkStatus::Ok : LinkStatus::Failed;
    xSemaphoreGive(gMutex);
    vTaskDelay(pdMS_TO_TICKS(waitMs));
  }
}

}  // namespace

Sky skyFromWmoCode(int code) {
  if (code >= 0 && code <= 2) {
    return Sky::Clear;  // clear, mainly clear, partly cloudy
  }
  if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82) || (code >= 95 && code <= 99)) {
    return Sky::Rain;  // drizzle, rain, showers, thunderstorms
  }
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) {
    return Sky::Snow;
  }
  return Sky::Cloudy;  // overcast, fog, and any unknown code
}

const char *skyName(Sky sky) {
  switch (sky) {
    case Sky::Clear:
      return "clear";
    case Sky::Cloudy:
      return "cloudy";
    case Sky::Rain:
      return "rain";
    case Sky::Snow:
      return "snow";
  }
  return "unknown";
}

void startWeatherTask(const char *ssid, const char *password) {
  gSsid = ssid;
  gPassword = password;
  gMutex = xSemaphoreCreateMutex();
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  // TLS needs a larger stack than the default Arduino task size.
  xTaskCreate(weatherTask, "weather", 12288, nullptr, 1, nullptr);
}

Weather latestWeather() {
  if (gMutex == nullptr) {
    return Weather{};
  }
  xSemaphoreTake(gMutex, portMAX_DELAY);
  Weather copy = gWeather;
  xSemaphoreGive(gMutex);
  if (copy.valid && millis() - copy.fetchedAtMs > kWeatherMaxAgeMs) {
    copy.valid = false;
  }
  return copy;
}

LinkStatus linkStatus() {
  if (gMutex == nullptr) {
    return LinkStatus::Connecting;
  }
  xSemaphoreTake(gMutex, portMAX_DELAY);
  const LinkStatus status = gStatus;
  xSemaphoreGive(gMutex);
  return status;
}
