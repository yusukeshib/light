#include <Adafruit_NeoPixel.h>
#include <Arduino.h>

// LED count check for the 7-row zigzag panel (17 LEDs per row, counted by hand).
//
// Data enters at the right end of the top row and snakes down, so row starts
// alternate between the right and left ends. Expected result:
//   - LED 0 (top row, right end):            red
//   - first LED of rows 2-7 (alternating ends): green
//   - LED 118 (bottom row, left end, last):   blue
//
// Wiring (see README): D2 -> SN74AHCT125N 1A (pin 2), 1Y (pin 3) -> 330 ohm ->
// strip DI. Strip BI -> GND. Strip power comes from the 12 V adapter directly.
constexpr uint8_t kDataPin = D2;
constexpr uint16_t kLedsPerRow = 17;
constexpr uint16_t kRows = 7;
constexpr uint16_t kLedCount = kLedsPerRow * kRows;  // 119
constexpr uint8_t kBrightness = 16;  // out of 255; keep low until power is checked

Adafruit_NeoPixel strip(kLedCount, kDataPin, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(115200);
  strip.begin();
  strip.setBrightness(kBrightness);
  strip.clear();
  strip.show();
}

void loop() {
  strip.clear();
  for (uint16_t row = 1; row < kRows; ++row) {
    strip.setPixelColor(row * kLedsPerRow, strip.Color(0, 255, 0));  // row start: green
  }
  strip.setPixelColor(0, strip.Color(255, 0, 0));              // first LED: red
  strip.setPixelColor(kLedCount - 1, strip.Color(0, 0, 255));  // last LED: blue
  // Resend every second so the LEDs recover after a data glitch.
  strip.show();
  Serial.printf("light: count check (%u rows x %u = %u LEDs), brightness=%u/255, uptime=%lu ms\n",
                kRows, kLedsPerRow, kLedCount, kBrightness,
                static_cast<unsigned long>(millis()));
  delay(1000);
}
