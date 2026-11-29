#pragma once

#include <Arduino.h>

#include "config.h"

// Linear color, 0-255 per channel before the global brightness is applied.
struct Rgb {
  float r = 0.0f;
  float g = 0.0f;
  float b = 0.0f;
};

// Indexed as frame[y][x]; y = 0 is the top row, x = 0 is the left end.
using Frame = Rgb[kPanelRows][kPanelColumns];

// Data enters at the right end of the top row and snakes down, so even rows run
// right-to-left and odd rows run left-to-right.
uint16_t panelIndex(uint16_t x, uint16_t y);

void panelBegin();
// brightness is the global 0-255 scale applied to every LED.
void panelShow(const Frame &frame, uint8_t brightness);
