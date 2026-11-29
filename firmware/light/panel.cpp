#include "panel.h"

#include <Adafruit_NeoPixel.h>

namespace {

Adafruit_NeoPixel gStrip(kLedCount, kDataPin, NEO_GRB + NEO_KHZ800);

uint8_t toByte(float value) {
  if (value <= 0.0f) {
    return 0;
  }
  if (value >= 255.0f) {
    return 255;
  }
  return static_cast<uint8_t>(value + 0.5f);
}

}  // namespace

uint16_t panelIndex(uint16_t x, uint16_t y) {
  const uint16_t rowStart = y * kPanelColumns;
  return (y % 2 == 0) ? rowStart + (kPanelColumns - 1 - x) : rowStart + x;
}

void panelBegin() {
  gStrip.begin();
  gStrip.setBrightness(kBrightness);
  gStrip.clear();
  gStrip.show();
}

void panelShow(const Frame &frame) {
  for (uint16_t y = 0; y < kPanelRows; ++y) {
    for (uint16_t x = 0; x < kPanelColumns; ++x) {
      const Rgb &c = frame[y][x];
      gStrip.setPixelColor(panelIndex(x, y), toByte(c.r), toByte(c.g), toByte(c.b));
    }
  }
  gStrip.show();
}
