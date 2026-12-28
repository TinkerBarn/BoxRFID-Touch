#include "../src/services/tag_writer.h"

#include <assert.h>
#include <string.h>

using namespace boxrfid;

static bool contains(const uint8_t* bytes, size_t length, const char* text, size_t textLength) {
  if (textLength > length) return false;
  for (size_t i = 0; i + textLength <= length; ++i)
    if (memcmp(bytes + i, text, textLength) == 0) return true;
  return false;
}

static void qidiBlockBuild() {
  TagRecord rec{};
  rec.format = TagFormat::QidiMifareClassic;
  rec.hasQidiIds = true;
  rec.qidiMaterialId = 41;
  rec.qidiColorId = 8;
  rec.qidiManufacturerId = 1;
  uint8_t block[16];
  memset(block, 0xA5, sizeof(block));
  assert(buildQidiBlock4(rec, block, sizeof(block)) == WriteError::None);
  assert(block[0] == 41 && block[1] == 8 && block[2] == 1);
  for (size_t i = 3; i < sizeof(block); ++i) assert(block[i] == 0);
  assert(buildQidiBlock4(rec, block, 15) == WriteError::InvalidRecord);
  rec.format = TagFormat::OpenSpoolNtag;
  assert(buildQidiBlock4(rec, block, sizeof(block)) == WriteError::FormatMismatch);
}

static void openSpoolNdefBuild() {
  TagRecord rec{};
  rec.format = TagFormat::OpenSpoolNtag;
  strcpy(rec.brand, "eSun");
  strcpy(rec.material, "ASA");
  strcpy(rec.colorHex, "#FF75B4");
  strcpy(rec.subtype, "Matte");
  char json[512]; size_t jsonLength = 0;
  // Basic records contain only the base OpenSpool fields. Data from a richer
  // profile must be rejected instead of silently disappearing on serialization.
  assert(buildOpenSpoolJson(rec, OpenSpoolTier::Basic, json, sizeof(json), &jsonLength) == WriteError::InvalidRecord);
  rec.subtype[0] = '\0';
  strcpy(rec.minTemp, "210");
  assert(buildOpenSpoolJson(rec, OpenSpoolTier::Basic, json, sizeof(json), &jsonLength) == WriteError::InvalidRecord);
  rec.minTemp[0] = '\0';
  assert(buildOpenSpoolJson(rec, OpenSpoolTier::Basic, json, sizeof(json), &jsonLength) == WriteError::None);
  assert(!strstr(json, "\"subtype\""));

  strcpy(rec.subtype, "Matte");
  strcpy(rec.alpha, "CC");
  strcpy(rec.minTemp, "210");
  strcpy(rec.maxTemp, "240");
  strcpy(rec.bedMinTemp, "50");
  strcpy(rec.bedMaxTemp, "70");
  assert(buildOpenSpoolJson(rec, OpenSpoolTier::Standard, json, sizeof(json), &jsonLength) == WriteError::None);
  assert(strstr(json, "\"subtype\":\"Matte\""));
  assert(strstr(json, "\"alpha\":\"CC\""));
  assert(strstr(json, "\"min_temp\":\"210\""));
  assert(strstr(json, "\"max_temp\":\"240\""));
  assert(strstr(json, "\"bed_min_temp\":\"50\""));
  assert(strstr(json, "\"bed_max_temp\":\"70\""));
  strcpy(rec.minTemp, "230");
  strcpy(rec.weight, "1000");
  strcpy(rec.diameter, "1.75");
  rec.additionalColorCount = 1;
  strcpy(rec.additionalColorHex[0], "#112233");

  assert(buildOpenSpoolJson(rec, OpenSpoolTier::Standard, json, sizeof(json), &jsonLength) == WriteError::InvalidRecord);
  assert(buildOpenSpoolJson(rec, OpenSpoolTier::Extended, json, sizeof(json), &jsonLength) == WriteError::None);
  assert(strstr(json, "\"subtype\":\"Matte\""));
  assert(jsonLength && strstr(json, "\"protocol\":\"openspool\"") != nullptr);
  assert(strstr(json, "\"additional_color_hexes\":[\"#112233\"]") != nullptr);

  // Keep the NDEF framing check on a compact Basic payload (short-record flag).
  rec = TagRecord{};
  rec.format = TagFormat::OpenSpoolNtag;
  strcpy(rec.brand, "eSun");
  strcpy(rec.material, "ASA");
  strcpy(rec.colorHex, "#FF75B4");
  assert(buildOpenSpoolJson(rec, OpenSpoolTier::Basic, json, sizeof(json), &jsonLength) == WriteError::None);
  uint8_t ndef[504]; size_t ndefLength = 0;
  assert(buildOpenSpoolNdef(json, jsonLength, ndef, sizeof(ndef), &ndefLength) == WriteError::None);
  assert(ndef[0] == 0x03 && ndef[ndefLength - 1] == 0xFE);
  assert(ndef[2] == 0xD2); // MB|ME|SR plus MIME TNF
  assert(contains(ndef, ndefLength, "application/json", 16));
  assert(buildOpenSpoolNdef(json, jsonLength, ndef, ndefLength - 1, &ndefLength) == WriteError::NdefTooLarge);
}

int main() {
  qidiBlockBuild();
  openSpoolNdefBuild();
}
