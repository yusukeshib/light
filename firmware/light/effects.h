#pragma once

#include <Arduino.h>

#include "light_settings.h"
#include "panel.h"
#include "weather.h"

enum class Scene : uint8_t {
  Solid,    // not raining: solid color from LightSettings
  Rain,     // raining: pure blue drops falling over the solid color
  Waiting,  // no (recent) weather data yet: all LEDs off
};

constexpr Scene kPreviewScenes[] = {Scene::Solid, Scene::Rain};

// Snow, clear, and cloudy are all shown as Solid; only rain is animated.
Scene sceneFor(const Weather &weather);
const char *sceneName(Scene scene);

class Effects {
 public:
  // Renders one frame for the scene at time nowMs using the given settings.
  void render(Scene scene, unsigned long nowMs, const LightSettings &settings, Frame &frame);

 private:
  struct Drop {
    bool active = false;
    float x = 0.0f;
    float y = 0.0f;
    float speed = 0.0f;  // rows per second
  };

  static constexpr int kMaxDrops = 32;
  static constexpr float kMaxGain = 8.0f;  // limits boosting of nearly black frames

  void rain(float dt, Frame &frame);

  bool initialized_ = false;
  Scene scene_ = Scene::Waiting;
  unsigned long lastMs_ = 0;
  float spawnAccumulator_ = 0.0f;
  Drop drops_[kMaxDrops];
};
