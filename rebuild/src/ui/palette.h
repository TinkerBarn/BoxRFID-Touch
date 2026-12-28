#pragma once

#include "../model/tag_record.h"

namespace boxrfid {
namespace ui {

struct ColorChoice {
  uint8_t qidiId;
  uint32_t rgb;
  const char* name;
};

uint8_t colorCount(TagFormat format);
ColorChoice colorChoice(TagFormat format, uint8_t index);
ColorChoice qidiColorById(uint8_t id);
const char* nearestColorName(uint32_t rgb);

} // namespace ui
} // namespace boxrfid
