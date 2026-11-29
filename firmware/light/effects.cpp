#include "effects.h"

#include <math.h>

namespace {

float randomFloat(float low, float high) {
  return low + (high - low) * (static_cast<float>(random(0, 10001)) / 10000.0f);
}

float averageLevel(const Rgb &c) { return (c.r + c.g + c.b) / 3.0f; }

// Moves dst toward c by k (0..1).
void blend(Rgb &dst, const Rgb &c, float k) {
  dst.r += (c.r - dst.r) * k;
  dst.g += (c.g - dst.g) * k;
  dst.b += (c.b - dst.b) * k;
}

void fill(Frame &frame, const Rgb &c) {
  for (uint16_t y = 0; y < kPanelRows; ++y) {
    for (uint16_t x = 0; x < kPanelColumns; ++x) {
      frame[y][x] = c;
    }
  }
}

// Blends a point at a fractional row position into the two nearest rows.
void splatRow(Frame &frame, int x, float y, const Rgb &c, float k) {
  const int y0 = static_cast<int>(floorf(y));
  const float fy = y - y0;
  if (y0 >= 0 && y0 < static_cast<int>(kPanelRows)) {
    blend(frame[y0][x], c, k * (1.0f - fy));
  }
  if (y0 + 1 >= 0 && y0 + 1 < static_cast<int>(kPanelRows)) {
    blend(frame[y0 + 1][x], c, k * fy);
  }
}

// Scales the frame so the average of all R, G, B values equals targetLevel,
// keeping the emitted light constant whatever the animation shows.
void normalize(Frame &frame, float targetLevel, float maxGain) {
  // Two passes: clipping at 255 lowers the average, so correct once more.
  for (int pass = 0; pass < 2; ++pass) {
    float sum = 0.0f;
    for (uint16_t y = 0; y < kPanelRows; ++y) {
      for (uint16_t x = 0; x < kPanelColumns; ++x) {
        sum += averageLevel(frame[y][x]);
      }
    }
    const float mean = sum / kLedCount;
    if (mean <= 0.01f) {
      return;
    }
    const float gain = fminf(targetLevel / mean, maxGain);
    for (uint16_t y = 0; y < kPanelRows; ++y) {
      for (uint16_t x = 0; x < kPanelColumns; ++x) {
        Rgb &c = frame[y][x];
        c.r = fminf(c.r * gain, 255.0f);
        c.g = fminf(c.g * gain, 255.0f);
        c.b = fminf(c.b * gain, 255.0f);
      }
    }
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
      // Same average light as the solid color, so switching is not noticeable
      // as a brightness change.
      normalize(frame, averageLevel(settings.color()), kMaxGain);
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
  // Pure blue (#0000FF) drops over the solid color.
  const Rgb dropColor{0, 0, 255};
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
    splatRow(frame, x, d.y, dropColor, 1.0f);
    splatRow(frame, x, d.y - 1.0f, dropColor, 1.0f);  // tail, fully dark too
    splatRow(frame, x, d.y - 2.0f, dropColor, 1.0f);
  }
}
