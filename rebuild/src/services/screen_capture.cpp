#include "screen_capture.h"

#include <stdlib.h>
#include <string.h>

namespace boxrfid {
namespace {

constexpr size_t kRowTableBytes = ScreenCapture::kHeight * sizeof(uint32_t);
constexpr size_t kGrowBytes = 4096;
constexpr size_t kMaximumBytes = 120 * 1024;
constexpr uint32_t kBmpInfoHeaderBytes = 40;
constexpr uint32_t kBmpPixelBytes = ScreenCapture::kBmpRowBytes * ScreenCapture::kHeight;

void put16(uint8_t* out, uint16_t value) {
  out[0] = static_cast<uint8_t>(value);
  out[1] = static_cast<uint8_t>(value >> 8);
}

void put32(uint8_t* out, uint32_t value) {
  put16(out, static_cast<uint16_t>(value));
  put16(out + 2, static_cast<uint16_t>(value >> 16));
}

uint16_t get16(const uint8_t* in) {
  return static_cast<uint16_t>(in[0] | (static_cast<uint16_t>(in[1]) << 8));
}

uint32_t get32(const uint8_t* in) {
  return static_cast<uint32_t>(get16(in)) |
         (static_cast<uint32_t>(get16(in + 2)) << 16);
}

void putBgr(uint8_t* out, uint16_t color) {
  const uint8_t red = static_cast<uint8_t>((color >> 11) & 0x1f);
  const uint8_t green = static_cast<uint8_t>((color >> 5) & 0x3f);
  const uint8_t blue = static_cast<uint8_t>(color & 0x1f);
  out[0] = static_cast<uint8_t>((blue << 3) | (blue >> 2));
  out[1] = static_cast<uint8_t>((green << 2) | (green >> 4));
  out[2] = static_cast<uint8_t>((red << 3) | (red >> 2));
}

}  // namespace

ScreenCapture::ScreenCapture()
    : data_(nullptr), length_(0), capacity_(0), rows_(0), failed_(false) {}

ScreenCapture::~ScreenCapture() { free(data_); }

bool ScreenCapture::reserve(size_t need) {
  if (length_ + need <= capacity_) return true;
  size_t next = capacity_;
  while (next < length_ + need) next += kGrowBytes;
  if (next > kMaximumBytes) return false;
  void* resized = realloc(data_, next);
  if (!resized) return false;
  data_ = static_cast<uint8_t*>(resized);
  capacity_ = next;
  return true;
}

void ScreenCapture::fail() {
  free(data_);
  data_ = nullptr;
  length_ = capacity_ = 0;
  failed_ = true;
}

bool ScreenCapture::begin() {
  free(data_);
  data_ = nullptr;
  length_ = capacity_ = 0;
  rows_ = 0;
  failed_ = false;
  if (!reserve(kRowTableBytes)) { fail(); return false; }
  memset(data_, 0, kRowTableBytes);
  length_ = kRowTableBytes;
  return true;
}

void ScreenCapture::clear() {
  free(data_);
  data_ = nullptr;
  length_ = capacity_ = 0;
  rows_ = 0;
  failed_ = false;
}

bool ScreenCapture::appendRow(const uint16_t* rgb565, uint16_t y) {
  if (failed_ || !data_ || !rgb565 || y != rows_ || y >= kHeight) {
    fail();
    return false;
  }
  put32(data_ + static_cast<size_t>(y) * sizeof(uint32_t),
        static_cast<uint32_t>(length_));
  uint16_t x = 0;
  while (x < kWidth) {
    const uint16_t color = rgb565[x];
    uint16_t run = 1;
    while (x + run < kWidth && rgb565[x + run] == color) ++run;
    if (!reserve(4)) { fail(); return false; }
    put16(data_ + length_, run);
    put16(data_ + length_ + 2, color);
    length_ += 4;
    x = static_cast<uint16_t>(x + run);
  }
  ++rows_;
  return true;
}

bool ScreenCapture::complete() const { return data_ && !failed_ && rows_ == kHeight; }

size_t ScreenCapture::compressedBytes() const { return complete() ? length_ : 0; }

void ScreenCapture::bmpHeader(uint8_t out[kBmpHeaderBytes]) const {
  memset(out, 0, kBmpHeaderBytes);
  const uint32_t fileBytes = static_cast<uint32_t>(kBmpHeaderBytes + kBmpPixelBytes);
  out[0] = 'B'; out[1] = 'M';
  put32(out + 2, fileBytes);
  put32(out + 10, kBmpHeaderBytes);
  put32(out + 14, kBmpInfoHeaderBytes);
  put32(out + 18, kWidth);
  put32(out + 22, kHeight);
  put16(out + 26, 1);
  put16(out + 28, 24);
  put32(out + 34, kBmpPixelBytes);
  put32(out + 38, 2835);
  put32(out + 42, 2835);
}

bool ScreenCapture::bmpRow(uint16_t fileRow, uint8_t out[kBmpRowBytes]) const {
  if (!complete() || !out || fileRow >= kHeight) return false;
  const uint16_t y = static_cast<uint16_t>(kHeight - 1 - fileRow);
  const uint8_t* in = data_ + get32(data_ + static_cast<size_t>(y) * sizeof(uint32_t));
  uint16_t x = 0;
  while (x < kWidth) {
    const uint16_t run = get16(in);
    const uint16_t color = get16(in + 2);
    in += 4;
    if (!run || x + run > kWidth) return false;
    for (uint16_t i = 0; i < run; ++i) putBgr(out + (x + i) * 3, color);
    x = static_cast<uint16_t>(x + run);
  }
  return true;
}

}  // namespace boxrfid
