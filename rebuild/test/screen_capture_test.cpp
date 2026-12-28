#include "services/screen_capture.h"

#include <cassert>
#include <cstdint>

int main() {
  boxrfid::ScreenCapture capture;
  assert(capture.begin());
  uint16_t row[boxrfid::ScreenCapture::kWidth];
  for (uint16_t y = 0; y < boxrfid::ScreenCapture::kHeight; ++y) {
    for (uint16_t x = 0; x < boxrfid::ScreenCapture::kWidth; ++x)
      row[x] = x < 160 ? 0x0000 : 0xFFFF;
    assert(capture.appendRow(row, y));
  }
  assert(capture.complete());
  assert(capture.compressedBytes() < 4096);
  uint8_t header[boxrfid::ScreenCapture::kBmpHeaderBytes] = {};
  capture.bmpHeader(header);
  assert(header[0] == 'B' && header[1] == 'M');
  assert(header[18] == 0x40 && header[19] == 0x01);  // width 320
  assert(header[22] == 0xF0 && header[23] == 0x00);  // height 240
  uint8_t pixels[boxrfid::ScreenCapture::kBmpRowBytes] = {};
  assert(capture.bmpRow(239, pixels));
  assert(pixels[0] == 0 && pixels[1] == 0 && pixels[2] == 0);
  assert(pixels[160 * 3] == 255 && pixels[160 * 3 + 1] == 255 && pixels[160 * 3 + 2] == 255);
  assert(!capture.bmpRow(240, pixels));
  capture.clear();
  assert(!capture.complete());
  return 0;
}
