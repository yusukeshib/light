// Rain-aware light for a 17 x 7 WS2815 panel driven by a XIAO ESP32C3.
//
// A background task fetches the current New York City weather from Open-Meteo
// every 15 minutes. The panel shows a solid color, or a rain animation while it
// rains. See README for wiring and setup.

#include <Arduino.h>

#include "config.h"
#include "effects.h"
#include "light_settings.h"
#include "panel.h"
#include "weather.h"

#if __has_include("secrets.h")
#include "secrets.h"
#define LIGHT_HAS_SECRETS 1
#else
#define LIGHT_HAS_SECRETS 0
#endif

#ifndef LIGHT_PREVIEW
#define LIGHT_PREVIEW 0
#endif

constexpr bool kPreview = LIGHT_PREVIEW || !LIGHT_HAS_SECRETS;

LightSettings gLightSettings;
Effects gEffects;
Frame gFrame;

Scene previewScene(unsigned long nowMs) {
  constexpr size_t kCount = sizeof(kPreviewScenes) / sizeof(kPreviewScenes[0]);
  return kPreviewScenes[(nowMs / kPreviewSceneMs) % kCount];
}

void setup() {
  Serial.begin(115200);
  panelBegin();
  if (!LIGHT_HAS_SECRETS) {
    Serial.println("light: secrets.h not found; showing preview (see README)");
  }
#if LIGHT_HAS_SECRETS
  if (!kPreview) {
    startWeatherTask(WIFI_SSID, WIFI_PASSWORD);
  }
#endif
}

void loop() {
  static Scene lastScene = Scene::Waiting;
  static bool logged = false;
  static unsigned long lastHeartbeatMs = 0;

  const unsigned long now = millis();
  const Scene scene = kPreview ? previewScene(now) : sceneFor(latestWeather());
  if (!logged || scene != lastScene) {
    Serial.printf("light: %sscene %s\n", kPreview ? "preview " : "", sceneName(scene));
    lastScene = scene;
    logged = true;
  }
  if (now - lastHeartbeatMs >= 30000) {
    lastHeartbeatMs = now;
    Serial.printf("light: running, scene %s, uptime=%lu ms\n", sceneName(scene), now);
  }

  gEffects.render(scene, now, gLightSettings, gFrame);
  if (!kPreview) {
    // Status indicator in the top-right LED: yellow while first connecting,
    // red while Wi-Fi or the weather fetch fails, off when everything is fine.
    Rgb &indicator = gFrame[0][kPanelColumns - 1];
    // Dim fixed levels (the earlier global brightness of 32/255 applied).
    switch (linkStatus()) {
      case LinkStatus::Connecting:
        indicator = Rgb{32, 20, 0};
        break;
      case LinkStatus::Failed:
        indicator = Rgb{32, 0, 0};
        break;
      case LinkStatus::Ok:
        break;
    }
  }
  panelShow(gFrame);
  delay(kFrameIntervalMs);
}
