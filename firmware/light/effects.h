#pragma once

#include <Arduino.h>

#include "panel.h"
#include "weather.h"

enum class Scene : uint8_t {
  Clear,
  Cloudy,
  Rain,
  Snow,
  Waiting,  // no (recent) weather data yet
};

constexpr Scene kPreviewScenes[] = {Scene::Clear, Scene::Cloudy, Scene::Rain, Scene::Snow};

Scene sceneFor(const Weather &weather);
const char *sceneName(Scene scene);

class Effects {
 public:
  // Renders one animation frame for the scene at time nowMs.
  void render(Scene scene, unsigned long nowMs, Frame &frame);

 private:
  struct Drop {
    bool active = false;
    float x = 0.0f;
    float y = 0.0f;
    float speed = 0.0f;  // rows per second
    float phase = 0.0f;  // sway phase for snow
  };

  static constexpr int kMaxDrops = 32;
  // Every frame is scaled so the average of all R, G and B values (0-255)
  // equals this. The emitted light (and power) then stays roughly constant
  // across all animations, as suits a light fixture.
  static constexpr float kTargetLevel = 60.0f;
  static constexpr float kMaxGain = 8.0f;  // limits boosting of nearly black frames

  void reset();
  void clear(float t, Frame &frame) const;
  void cloudy(float t, Frame &frame) const;
  void rain(float dt, Frame &frame);
  void snow(float dt, float t, Frame &frame);
  void waiting(float t, Frame &frame) const;
  static void normalize(Frame &frame);

  bool initialized_ = false;
  Scene scene_ = Scene::Waiting;
  unsigned long lastMs_ = 0;
  float spawnAccumulator_ = 0.0f;
  Drop drops_[kMaxDrops];
};
