#include <Adafruit_NeoPixel.h>
#include <Arduino.h>

// First WS2815 test: light only the first 3 LEDs, dimly, as red / green / blue.
//
// Wiring (see README): D2 -> SN74AHCT125N 1A (pin 2), 1Y (pin 3) -> 330 ohm ->
// strip DI. Strip BI -> GND. Strip power comes from the 12 V adapter directly.
//
// kClearCount is larger than the estimated LED count (about 126) so that any
// LED lit by noise during wiring is turned off. Sending data for LEDs that do
// not exist is harmless.
constexpr uint8_t kDataPin = D2;
constexpr uint16_t kClearCount = 150;
constexpr uint8_t kBrightness = 16;  // out of 255; keep low until power is checked

Adafruit_NeoPixel strip(kClearCount, kDataPin, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(115200);
  strip.begin();
  strip.setBrightness(kBrightness);
  strip.clear();
  strip.show();
}

void loop() {
  strip.clear();
  strip.setPixelColor(0, strip.Color(255, 0, 0));  // LED 1: red
  strip.setPixelColor(1, strip.Color(0, 255, 0));  // LED 2: green
  strip.setPixelColor(2, strip.Color(0, 0, 255));  // LED 3: blue
  // Resend every second so the LEDs recover if the strip is powered after the
  // XIAO or a data glitch occurs.
  strip.show();
  Serial.printf("light: LED test (first 3 = red, green, blue), brightness=%u/255, uptime=%lu ms\n",
                kBrightness, static_cast<unsigned long>(millis()));
  delay(1000);
}
