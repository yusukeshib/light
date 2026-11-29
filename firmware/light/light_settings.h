#pragma once

#include <Arduino.h>

#include "panel.h"

// Runtime-adjustable light output. Everything shown (the solid color and the
// rain animation) follows these values, so a future smart-lighting feature only
// needs to update this struct.
//
// Currently read and written only from the Arduino loop task. If another task
// (for example Wi-Fi control) changes it later, protect access with a mutex.
struct LightSettings {
  // Global LED brightness, 0-255. At 32, a full white frame is estimated at
  // roughly 0.4 A at 12 V; raise it only after checking wires stay cool.
  uint8_t brightness = 32;
  // Solid color when it is not raining (0-255 per channel, before brightness).
  // The rain animation is scaled to the same average level.
  Rgb color{255, 170, 90};  // warm white
};

extern LightSettings gLightSettings;
