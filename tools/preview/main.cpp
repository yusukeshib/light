// Renders the firmware's scenes (solid color and rain) to raw RGB24 frames on stdout.
// Usage: preview <fps> <seconds-per-scene>; pipe into ffmpeg (see Makefile).
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "effects.h"

namespace {

// One image pixel per LED; ffmpeg scales it up with nearest-neighbor.
constexpr int kWidth = kPanelColumns;
constexpr int kHeight = kPanelRows;

uint8_t clampByte(float v) { return v <= 0 ? 0 : (v >= 255 ? 255 : static_cast<uint8_t>(v)); }

void draw(const Frame &frame, std::vector<uint8_t> &image) {
  for (int y = 0; y < kHeight; ++y) {
    for (int x = 0; x < kWidth; ++x) {
      const Rgb &c = frame[y][x];
      uint8_t *p = &image[(y * kWidth + x) * 3];
      p[0] = clampByte(c.r);
      p[1] = clampByte(c.g);
      p[2] = clampByte(c.b);
    }
  }
}

}  // namespace

int main(int argc, char **argv) {
  const int fps = argc > 1 ? std::atoi(argv[1]) : 25;
  const int seconds = argc > 2 ? std::atoi(argv[2]) : 6;
  std::srand(1);
  Effects effects;
  const LightSettings settings;
  Frame frame;
  std::vector<uint8_t> image(kWidth * kHeight * 3);
  unsigned long now = 0;
  for (Scene scene : kPreviewScenes) {
    std::fprintf(stderr, "%s\n", sceneName(scene));
    for (int i = 0; i < fps * seconds; ++i) {
      effects.render(scene, now, settings, frame);
      draw(frame, image);
      std::fwrite(image.data(), 1, image.size(), stdout);
      now += 1000 / fps;
    }
  }
  std::fprintf(stderr, "size %dx%d\n", kWidth, kHeight);
  return 0;
}
