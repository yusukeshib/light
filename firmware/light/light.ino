#include <Adafruit_NeoPixel.h>
#include <Arduino.h>

// Rainbow gradient across the 7-row zigzag panel (17 LEDs per row, 119 total).
//
// Data enters at the right end of the top row and snakes down, so even rows
// (0, 2, 4, 6) run right-to-left and odd rows run left-to-right. Each LED is
// mapped to its physical column so the rainbow runs horizontally across the
// panel and scrolls slowly.
//
// Wiring (see README): D2 -> SN74AHCT125N 1A (pin 2), 1Y (pin 3) -> 330 ohm ->
// strip DI. Strip BI -> GND. Strip power comes from the 12 V adapter directly.
constexpr uint8_t kDataPin = D2;
constexpr uint16_t kLedsPerRow = 17;
constexpr uint16_t kRows = 7;
constexpr uint16_t kLedCount = kLedsPerRow * kRows;  // 119
// Out of 255. At 32 the whole rainbow is estimated to draw well under 0.5 A at
// 12 V; raise it only after checking that wires and connectors stay cool.
constexpr uint8_t kBrightness = 32;
constexpr unsigned long kFrameIntervalMs = 20;
constexpr uint16_t kHueStepPerFrame = 512;  // full cycle in about 2.5 seconds

Adafruit_NeoPixel strip(kLedCount, kDataPin, NEO_GRB + NEO_KHZ800);

// Physical column (0 = left end, kLedsPerRow - 1 = right end) of a data index.
uint16_t columnOf(uint16_t index) {
  const uint16_t row = index / kLedsPerRow;
  const uint16_t pos = index % kLedsPerRow;
  return (row % 2 == 0) ? (kLedsPerRow - 1 - pos) : pos;
}

void setup() {
  Serial.begin(115200);
  strip.begin();
  strip.setBrightness(kBrightness);
  strip.clear();
  strip.show();
}

void loop() {
  static uint16_t hueOffset = 0;
  static unsigned long lastLogMs = 0;

  for (uint16_t i = 0; i < kLedCount; ++i) {
    const uint16_t hue =
        hueOffset + static_cast<uint32_t>(columnOf(i)) * 65536UL / kLedsPerRow;
    strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue)));
  }
  strip.show();
  hueOffset += kHueStepPerFrame;

  const unsigned long now = millis();
  if (now - lastLogMs >= 1000) {
    lastLogMs = now;
    Serial.printf("light: rainbow, %u LEDs, brightness=%u/255, uptime=%lu ms\n",
                  kLedCount, kBrightness, now);
  }
  delay(kFrameIntervalMs);
}
