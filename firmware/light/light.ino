#include <Arduino.h>

// USB-only first test: no external pins or LED power supply required.
void setup() {
  Serial.begin(115200);
}

void loop() {
  Serial.printf("light: hello from %s, uptime=%lu ms\n",
                ESP.getChipModel(), static_cast<unsigned long>(millis()));
  delay(1000);
}
