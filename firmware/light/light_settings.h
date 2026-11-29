#pragma once

#include <Arduino.h>
#include <math.h>

#include "panel.h"

// Runtime-adjustable light output as hue / saturation / brightness. Everything
// shown (the solid color and the rain animation) follows these values, so a
// future smart-lighting feature only needs to update this struct.
//
// Currently read and written only from the Arduino loop task. If another task
// (for example Wi-Fi control) changes it later, protect access with a mutex.
struct LightSettings {
  // Hue in degrees, 0-360: 0 red, 60 yellow, 120 green, 240 blue.
  float hue = 30.0f;
  // Saturation, 0-1: 0 is white, 1 is the pure hue.
  float saturation = 0.65f;
  // Global LED brightness, 0-255. At 32, a full white frame is estimated at
  // roughly 0.4 A at 12 V; raise it only after checking wires stay cool.
  uint8_t brightness = 32;

  // The solid color at full value (0-255 per channel, before brightness).
  // The defaults give a warm white of about (255, 172, 89).
  Rgb color() const {
    float h = fmodf(hue, 360.0f);
    if (h < 0.0f) {
      h += 360.0f;
    }
    const float s = saturation < 0.0f ? 0.0f : (saturation > 1.0f ? 1.0f : saturation);
    const float c = s;  // chroma at value 1
    const float x = c * (1.0f - fabsf(fmodf(h / 60.0f, 2.0f) - 1.0f));
    const float m = 1.0f - c;
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    if (h < 60.0f) {
      r = c, g = x;
    } else if (h < 120.0f) {
      r = x, g = c;
    } else if (h < 180.0f) {
      g = c, b = x;
    } else if (h < 240.0f) {
      g = x, b = c;
    } else if (h < 300.0f) {
      r = x, b = c;
    } else {
      r = c, b = x;
    }
    return {(r + m) * 255.0f, (g + m) * 255.0f, (b + m) * 255.0f};
  }
};

extern LightSettings gLightSettings;
