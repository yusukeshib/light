#include "effects.h"

#include <math.h>

namespace {

constexpr float kPi = 3.14159265f;

float randomFloat(float low, float high) {
  return low + (high - low) * (static_cast<float>(random(0, 10001)) / 10000.0f);
}

float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }

Rgb scaled(const Rgb &c, float k) { return {c.r * k, c.g * k, c.b * k}; }

void add(Rgb &dst, const Rgb &c, float k) {
  dst.r += c.r * k;
  dst.g += c.g * k;
  dst.b += c.b * k;
}

void fill(Frame &frame, const Rgb &c) {
  for (uint16_t y = 0; y < kPanelRows; ++y) {
    for (uint16_t x = 0; x < kPanelColumns; ++x) {
      frame[y][x] = c;
    }
  }
}

bool inside(int x, int y) {
  return x >= 0 && y >= 0 && x < static_cast<int>(kPanelColumns) &&
         y < static_cast<int>(kPanelRows);
}

// Adds a point at a fractional position, spread over the nearest pixels.
void splat(Frame &frame, float x, float y, const Rgb &c, float k) {
  const int x0 = static_cast<int>(floorf(x));
  const int y0 = static_cast<int>(floorf(y));
  const float fx = x - x0;
  const float fy = y - y0;
  const float weights[4] = {(1 - fx) * (1 - fy), fx * (1 - fy), (1 - fx) * fy, fx * fy};
  const int xs[4] = {x0, x0 + 1, x0, x0 + 1};
  const int ys[4] = {y0, y0, y0 + 1, y0 + 1};
  for (int i = 0; i < 4; ++i) {
    if (inside(xs[i], ys[i])) {
      add(frame[ys[i]][xs[i]], c, k * weights[i]);
    }
  }
}

}  // namespace

Scene sceneFor(const Weather &weather) {
  if (!weather.valid) {
    return Scene::Waiting;
  }
  switch (weather.sky) {
    case Sky::Clear:
      return Scene::Clear;
    case Sky::Cloudy:
      return Scene::Cloudy;
    case Sky::Rain:
      return Scene::Rain;
    case Sky::Snow:
      return Scene::Snow;
  }
  return Scene::Waiting;
}

const char *sceneName(Scene scene) {
  switch (scene) {
    case Scene::Clear:
      return "clear";
    case Scene::Cloudy:
      return "cloudy";
    case Scene::Rain:
      return "rain";
    case Scene::Snow:
      return "snow";
    case Scene::Waiting:
      return "waiting for weather";
  }
  return "unknown";
}

void Effects::render(Scene scene, unsigned long nowMs, Frame &frame) {
  if (!initialized_ || scene != scene_) {
    scene_ = scene;
    reset();
    lastMs_ = nowMs;
    initialized_ = true;
  }
  float dt = static_cast<float>(nowMs - lastMs_) / 1000.0f;
  if (dt > 0.1f) {
    dt = 0.1f;
  }
  lastMs_ = nowMs;
  // Wrap hourly so float precision stays good over long uptimes.
  const float t = static_cast<float>(nowMs % 3600000UL) / 1000.0f;

  switch (scene) {
    case Scene::Clear:
      clear(t, frame);
      break;
    case Scene::Cloudy:
      cloudy(t, frame);
      break;
    case Scene::Rain:
      rain(dt, frame);
      break;
    case Scene::Snow:
      snow(dt, t, frame);
      break;
    case Scene::Waiting:
      waiting(t, frame);
      break;
  }
  normalize(frame);
}

void Effects::normalize(Frame &frame) {
  // Two passes: clipping at 255 lowers the average, so correct once more.
  for (int pass = 0; pass < 2; ++pass) {
    float sum = 0.0f;
    for (uint16_t y = 0; y < kPanelRows; ++y) {
      for (uint16_t x = 0; x < kPanelColumns; ++x) {
        const Rgb &c = frame[y][x];
        sum += (c.r + c.g + c.b) / 3.0f;
      }
    }
    const float mean = sum / kLedCount;
    if (mean <= 0.01f) {
      return;
    }
    float gain = kTargetLevel / mean;
    if (gain > kMaxGain) {
      gain = kMaxGain;
    }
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

void Effects::reset() {
  spawnAccumulator_ = 0.0f;
  for (Drop &d : drops_) {
    d.active = false;
  }
}

void Effects::clear(float t, Frame &frame) const {
  const Rgb top{255, 170, 30};
  const Rgb bottom{255, 85, 0};
  for (uint16_t y = 0; y < kPanelRows; ++y) {
    const float k = static_cast<float>(y) / (kPanelRows - 1);
    const Rgb base{top.r + (bottom.r - top.r) * k, top.g + (bottom.g - top.g) * k,
                   top.b + (bottom.b - top.b) * k};
    for (uint16_t x = 0; x < kPanelColumns; ++x) {
      const float shimmer = 0.5f + 0.25f * sinf(x * 0.9f + t * 1.3f) +
                            0.25f * sinf(y * 1.7f - t * 0.8f + x * 0.35f);
      frame[y][x] = scaled(base, 0.55f + 0.45f * shimmer);
    }
  }
}

void Effects::cloudy(float t, Frame &frame) const {
  for (uint16_t y = 0; y < kPanelRows; ++y) {
    for (uint16_t x = 0; x < kPanelColumns; ++x) {
      const float n =
          0.5f + 0.5f * sinf(x * 0.45f + t * 0.35f + 1.5f * sinf(y * 0.6f + t * 0.25f));
      const float v = 40.0f + 75.0f * n;
      frame[y][x] = {v, v, v * 1.08f};
    }
  }
}

void Effects::rain(float dt, Frame &frame) {
  fill(frame, Rgb{0, 2, 22});
  spawnAccumulator_ += 14.0f * dt;  // drops per second
  while (spawnAccumulator_ >= 1.0f) {
    spawnAccumulator_ -= 1.0f;
    for (Drop &d : drops_) {
      if (!d.active) {
        d.active = true;
        d.x = static_cast<float>(random(0, kPanelColumns));
        d.y = -1.0f;
        d.speed = randomFloat(8.0f, 11.0f);
        break;
      }
    }
  }
  const Rgb dropColor{70, 130, 255};
  for (Drop &d : drops_) {
    if (!d.active) {
      continue;
    }
    d.y += d.speed * dt;
    if (d.y - 1.0f > kPanelRows) {
      d.active = false;
      continue;
    }
    splat(frame, d.x, d.y, dropColor, 1.0f);
    splat(frame, d.x, d.y - 1.0f, dropColor, 0.35f);  // short tail
  }
}

void Effects::snow(float dt, float t, Frame &frame) {
  fill(frame, Rgb{0, 0, 10});
  spawnAccumulator_ += 3.0f * dt;  // flakes per second
  while (spawnAccumulator_ >= 1.0f) {
    spawnAccumulator_ -= 1.0f;
    for (Drop &d : drops_) {
      if (!d.active) {
        d.active = true;
        d.x = randomFloat(0.0f, kPanelColumns - 1.0f);
        d.y = -0.5f;
        d.speed = randomFloat(1.2f, 2.0f);
        d.phase = randomFloat(0.0f, 2.0f * kPi);
        break;
      }
    }
  }
  const Rgb flakeColor{210, 210, 235};
  for (Drop &d : drops_) {
    if (!d.active) {
      continue;
    }
    d.y += d.speed * dt;
    if (d.y > kPanelRows + 0.5f) {
      d.active = false;
      continue;
    }
    splat(frame, d.x + 0.6f * sinf(d.phase + t * 1.5f), d.y, flakeColor, 1.0f);
  }
}

void Effects::waiting(float t, Frame &frame) const {
  fill(frame, Rgb{0, 0, 0});
  // A dim dot sweeping back and forth along the middle row.
  const float span = kPanelColumns - 1.0f;
  const float phase = fmodf(t * 6.0f, 2.0f * span);
  const float pos = phase <= span ? phase : 2.0f * span - phase;
  const Rgb color{30, 60, 140};
  const uint16_t y = kPanelRows / 2;
  for (uint16_t x = 0; x < kPanelColumns; ++x) {
    const float k = clamp01(1.0f - fabsf(x - pos) / 2.5f);
    add(frame[y][x], color, k);
  }
}
