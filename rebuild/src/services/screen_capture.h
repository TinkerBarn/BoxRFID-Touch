#pragma once

#include <stddef.h>
#include <stdint.h>

namespace boxrfid {

class ScreenCapture {
 public:
  static constexpr uint16_t kWidth = 320;
  static constexpr uint16_t kHeight = 240;
  static constexpr size_t kBmpHeaderBytes = 54;
  static constexpr size_t kBmpRowBytes = kWidth * 3U;

  ScreenCapture();
  ~ScreenCapture();
  ScreenCapture(const ScreenCapture&) = delete;
  ScreenCapture& operator=(const ScreenCapture&) = delete;

  bool begin();
  void clear();
  bool appendRow(const uint16_t* rgb565, uint16_t y);
  bool complete() const;
  size_t compressedBytes() const;
  void bmpHeader(uint8_t out[kBmpHeaderBytes]) const;
  bool bmpRow(uint16_t fileRow, uint8_t out[kBmpRowBytes]) const;

 private:
  bool reserve(size_t need);
  void fail();
  uint8_t* data_;
  size_t length_;
  size_t capacity_;
  uint16_t rows_;
  bool failed_;
};

}  // namespace boxrfid
