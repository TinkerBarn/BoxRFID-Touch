#pragma once

#include <stddef.h>
#include <stdint.h>

namespace boxrfid {

enum class TagFormat : uint8_t { Unknown, QidiMifareClassic, OpenSpoolNtag };
enum class QidiModel : uint8_t { Plus4, Q2, Max4 };
enum class OpenSpoolTier : uint8_t { Unknown, Basic, Standard, Extended };

struct MaterialIdName {
  uint8_t id; // OpenSpool stores the name directly and leaves this at zero.
  const char* name;
};
struct MaterialCatalog {
  const MaterialIdName* items;
  uint8_t count;
};
MaterialCatalog materialCatalog(TagFormat format, QidiModel model = QidiModel::Plus4);

struct VariantCatalog {
  const char* const* items;
  uint8_t count;
  const char* at(uint8_t index) const { return index < count ? items[index] : ""; }
};
VariantCatalog variantCatalog(TagFormat format, OpenSpoolTier tier);

enum class DecodeError : uint8_t {
  None,
  NullInput,
  TooShort,
  TooLarge,
  InvalidJson,
  WrongProtocol,
  MissingMaterial,
  InvalidField,
};

struct TagRecord {
  TagFormat format = TagFormat::Unknown;
  OpenSpoolTier openSpoolTier = OpenSpoolTier::Unknown;
  QidiModel qidiModel = QidiModel::Plus4;

  bool hasQidiIds = false;
  uint8_t qidiMaterialId = 0;
  uint8_t qidiColorId = 0;
  uint8_t qidiManufacturerId = 0;
  uint16_t qidiNozzleMin = 0, qidiNozzleMax = 0;
  uint16_t qidiBoxMin = 0, qidiBoxMax = 0;

  char brand[48] = {};
  char material[48] = {};
  char subtype[48] = {};
  char colorHex[10] = {};
  char alpha[8] = {};
  char minTemp[12] = {};
  char maxTemp[12] = {};
  char bedMinTemp[12] = {};
  char bedMaxTemp[12] = {};
  char weight[16] = {};
  char diameter[16] = {};
  char additionalColorHex[4][10] = {};
  uint8_t additionalColorCount = 0;
};

// Decodes the existing QIDI block 4 layout while keeping all raw IDs.
DecodeError decodeQidiBlock4(const uint8_t* block, size_t length,
                             QidiModel model, TagRecord* out);

// Decodes a JSON payload from an OpenSpool application/json NDEF record.
// This function does not access NFC hardware and accepts at most 1024 bytes.
DecodeError decodeOpenSpoolJson(const char* json, size_t length, TagRecord* out);

const char* qidiMaterialName(QidiModel model, uint8_t id);
const char* qidiColorName(uint8_t id);
const char* qidiManufacturerName(uint8_t id);

} // namespace boxrfid
