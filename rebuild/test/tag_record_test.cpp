#include "../src/model/tag_record.h"

#include <assert.h>
#include <string.h>

using namespace boxrfid;

static void qidiTests() {
  uint8_t block[16] = {41, 8, 1};
  TagRecord rec;
  assert(decodeQidiBlock4(block, sizeof(block), QidiModel::Plus4, &rec) == DecodeError::None);
  assert(rec.format == TagFormat::QidiMifareClassic && rec.hasQidiIds);
  assert(rec.qidiMaterialId == 41 && strcmp(rec.material, "PETG") == 0);
  assert(strcmp(rec.subtype, "Lemon Yellow") == 0 && strcmp(rec.brand, "QIDI") == 0);
  assert(strcmp(qidiMaterialName(QidiModel::Q2, 41), "PETG Rapido") == 0);
  assert(decodeQidiBlock4(block, 15, QidiModel::Plus4, &rec) == DecodeError::TooShort);
  block[0] = 250;
  assert(decodeQidiBlock4(block, sizeof(block), QidiModel::Plus4, &rec) == DecodeError::None);
  assert(rec.qidiMaterialId == 250 && rec.material[0] == '\0');
}

static void openSpoolTests() {
  const auto os = TagFormat::OpenSpoolNtag;
  assert(variantCatalog(os, OpenSpoolTier::Basic).count == 0);
  assert(!*variantCatalog(os, OpenSpoolTier::Basic).at(6));
  assert(!*variantCatalog(TagFormat::QidiMifareClassic, OpenSpoolTier::Standard).at(6));
  const auto variants = variantCatalog(os, OpenSpoolTier::Standard);
  assert(variants.count == 9 && !*variants.at(0) && !*variants.at(9));
  assert(strcmp(variants.at(6), "HF") == 0);
  assert(strcmp(variantCatalog(os, OpenSpoolTier::Extended).at(8), "95A HF") == 0);
  const char basic[] = R"({"protocol":"openspool","brand":"eSun","type":"ASA","color_hex":"ff75b4"})";
  TagRecord rec;
  assert(decodeOpenSpoolJson(basic, sizeof(basic)-1, &rec) == DecodeError::None);
  assert(rec.format == TagFormat::OpenSpoolNtag && rec.openSpoolTier == OpenSpoolTier::Basic);
  assert(strcmp(rec.brand,"eSun")==0 && strcmp(rec.material,"ASA")==0);
  assert(strcmp(rec.colorHex,"#FF75B4")==0);

  const char extended[] = R"({"protocol":"openspool","type":"PETG-CF","color_hex":"#83CEFF","subtype":"CF","min_temp":230,"bed_max_temp":"90","weight":1000,"diameter":1.75,"additional_color_hexes":["112233","#445566"]})";
  assert(decodeOpenSpoolJson(extended, sizeof(extended)-1, &rec) == DecodeError::None);
  assert(rec.openSpoolTier == OpenSpoolTier::Extended && rec.additionalColorCount == 2);
  assert(strcmp(rec.subtype,"CF")==0 && strcmp(rec.minTemp,"230")==0);
  assert(strcmp(rec.bedMaxTemp,"90")==0 && strcmp(rec.diameter,"1.75")==0);
  assert(strcmp(rec.additionalColorHex[0],"#112233")==0);

  const char wrong[] = R"({"protocol":"other","type":"PLA"})";
  assert(decodeOpenSpoolJson(wrong, sizeof(wrong)-1, &rec) == DecodeError::WrongProtocol);
  const char badColor[] = R"({"protocol":"openspool","type":"PLA","color_hex":"nope"})";
  assert(decodeOpenSpoolJson(badColor, sizeof(badColor)-1, &rec) == DecodeError::InvalidField);
  assert(decodeOpenSpoolJson("{", 1, &rec) == DecodeError::InvalidJson);
  char oversized[1025] = {};
  assert(decodeOpenSpoolJson(oversized, sizeof(oversized), &rec) == DecodeError::TooLarge);
}

int main() {
  qidiTests();
  openSpoolTests();
}
