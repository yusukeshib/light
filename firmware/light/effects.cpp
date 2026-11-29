#include "effects.h"

#include <math.h>

namespace {

float randomFloat(float low, float high) {
  return low + (high - low) * (static_cast<float>(random(0, 10001)) / 10000.0f);
}

void fill(Frame &frame, const Rgb &c) {
  for (uint16_t y = 0; y < kPanelRows; ++y) {
    for (uint16_t x = 0; x < kPanelColumns; ++x) {
      frame[y][x] = c;
    }
  }
}

// Paints the LED in the row containing y (no blending between rows).
void paintRow(Frame &frame, int x, float y, const Rgb &c) {
  const int row = static_cast<int>(floorf(y));
  if (row >= 0 && row < static_cast<int>(kPanelRows)) {
    frame[row][x] = c;
  }
}

}  // namespace

Scene sceneFor(const Weather &weather) {
  if (!weather.valid) {
    return Scene::Waiting;
  }
  return weather.sky == Sky::Rain ? Scene::Rain : Scene::Solid;
}

const char *sceneName(Scene scene) {
  switch (scene) {
    case Scene::Solid:
      return "solid (no rain)";
    case Scene::Rain:
      return "rain";
    case Scene::Waiting:
      return "off (no weather yet)";
  }
  return "unknown";
}

void Effects::render(Scene scene, unsigned long nowMs, const LightSettings &settings,
                     Frame &frame) {
  if (!initialized_ || scene != scene_) {
    scene_ = scene;
    spawnAccumulator_ = 0.0f;
    for (Drop &d : drops_) {
      d.active = false;
    }
    lastMs_ = nowMs;
    initialized_ = true;
  }
  float dt = static_cast<float>(nowMs - lastMs_) / 1000.0f;
  if (dt > 0.1f) {
    dt = 0.1f;
  }
  lastMs_ = nowMs;

  switch (scene) {
    case Scene::Solid:
      fill(frame, settings.color());
      break;
    case Scene::Rain:
      // Drops fall over the solid color so the room stays lit while raining.
      fill(frame, settings.color());
      rain(dt, frame);
      break;
    case Scene::Waiting:
      fill(frame, Rgb{0, 0, 0});
      break;
  }
}

void Effects::rain(float dt, Frame &frame) {
  spawnAccumulator_ += 8.0f * dt;  // drops per second
  while (spawnAccumulator_ >= 1.0f) {
    spawnAccumulator_ -= 1.0f;
    for (Drop &d : drops_) {
      if (!d.active) {
        d.active = true;
        d.x = static_cast<float>(random(0, kPanelColumns));
        d.y = -1.0f;
        d.speed = randomFloat(4.0f, 6.0f);
        break;
      }
    }
  }
  // Fixed blue, independent of the background brightness. This equals pure
  // blue (#0000FF) at the earlier global brightness of 32/255.
  const Rgb dropColor{0, 0, 32};
  for (Drop &d : drops_) {
    if (!d.active) {
      continue;
    }
    d.y += d.speed * dt;
    if (d.y - 2.0f > kPanelRows) {
      d.active = false;
      continue;
    }
    const int x = static_cast<int>(d.x);
    // Head plus a two-row tail, all the same solid blue.
    paintRow(frame, x, d.y, dropColor);
    paintRow(frame, x, d.y - 1.0f, dropColor);
    paintRow(frame, x, d.y - 2.0f, dropColor);
  }
}
