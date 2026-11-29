// Minimal Arduino shim so firmware/light/effects.cpp can run on the host.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

constexpr uint8_t D2 = 4;

inline long random(long low, long high) {
  return high <= low ? low : low + std::rand() % (high - low);
}
