#include <Arduino.h>

// D2 (GPIO4) output test: toggles the planned LED data pin every 2 seconds so
// its solder joint can be checked with a multimeter. Connect nothing to D2 yet;
// only touch it with the meter probe (black probe on GND).
constexpr uint8_t kTestPin = D2;
constexpr unsigned long kToggleIntervalMs = 2000;
// Diagnostic: set to true to keep D2 HIGH, which is easier to read on a slow
// auto-ranging multimeter than a 2-second toggle.
constexpr bool kHoldHigh = false;

void setup() {
  Serial.begin(115200);
  pinMode(kTestPin, OUTPUT);
  digitalWrite(kTestPin, LOW);
}

void loop() {
  static bool isHigh = false;
  isHigh = kHoldHigh ? true : !isHigh;
  digitalWrite(kTestPin, isHigh ? HIGH : LOW);
  Serial.printf("light: D2 %s, uptime=%lu ms\n",
                isHigh ? "HIGH (about 3.3V)" : "LOW (0V)",
                static_cast<unsigned long>(millis()));
  delay(kToggleIntervalMs);
}
