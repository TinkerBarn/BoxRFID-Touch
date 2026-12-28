#include "tag_record.h"

#include <ArduinoJson.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "../services/qidi_cfg.h"

namespace boxrfid {
namespace {

// Keep the most frequently used profiles on the first CYD picker page.
static const MaterialIdName PLUS4_MATERIALS[] = {
  {1,"PLA"},{41,"PETG"},{11,"ABS"},{18,"ASA"},{50,"TPU"},{7,"PLA Basic"},
  {2,"PLA Matte"},{3,"PLA Metal"},{4,"PLA Silk"},{5,"PLA-CF"},
  {6,"PLA-Wood"},{8,"PLA Matte Basic"},
  {12,"ABS-GF"},{13,"ABS-Metal"},{14,"ABS-Odorless"},
  {19,"ASA-AERO"},{24,"UltraPA"},{25,"PA12-CF"},{26,"UltraPA-CF25"},
  {30,"PAHT-CF"},{31,"PAHT-GF"},{32,"Support For PAHT"},
  {33,"Support For PET/PA"},{34,"PC/ABS-FR"},{37,"PET-CF"},{38,"PET-GF"},
  {39,"PETG Basic"},{40,"PETG-Though"},{44,"PPS-CF"},
  {45,"PETG Translucent"},{47,"PVA"},{49,"TPU-AERO"}
};
// Legacy OpenSpool DEFAULT_MATERIALS_OS, in its original display order.
static const MaterialIdName OPEN_SPOOL_MATERIALS[] = {
  {0,"PLA"},{0,"PETG"},{0,"ABS"},{0,"ASA"},{0,"TPU"},{0,"PA"},
  {0,"PA12"},{0,"PC"},{0,"PEEK"},{0,"PVA"},{0,"HIPS"},{0,"PCTG"},
  {0,"PLA-CF"},{0,"PETG-CF"},{0,"PA-CF"}
};
// BoxRFID DEFAULT_OS_VARIANTS. The empty entry clears the optional subtype.
static const char* const OPEN_SPOOL_VARIANTS[] = {
  "", "Basic", "Matte", "SnapSpeed", "Silk", "Support", "HF", "95A", "95A HF"
};
static const MaterialIdName Q2_MATERIALS[] = {
  {1,"PLA Rapido"},{2,"PLA Matte"},{3,"PLA Metal"},{4,"PLA Silk"},
  {5,"PLA-CF"},{6,"PLA-Wood"},{7,"PLA Basic"},{8,"PLA Matte Basic"},
  {10,"Support For PLA"},{11,"ABS Rapido"},{12,"ABS-GF"},{13,"ABS-Metal"},
  {14,"ABS-Odorless"},{18,"ASA"},{19,"ASA-Aero"},{20,"ASA-CF"},{23,"PC"},
  {24,"UltraPA"},{25,"PA-CF"},{26,"UltraPA-CF25"},{27,"PA12-CF"},
  {30,"PAHT-CF"},{31,"PAHT-GF"},{32,"Support For PAHT"},
  {33,"Support For PET/PA"},{34,"PC/ABS-FR"},{35,"TPEE"},{36,"PEBA"},
  {37,"PET-CF"},{38,"PET-GF"},{39,"PETG Basic"},{40,"PETG-Tough"},
  {41,"PETG Rapido"},{42,"PETG-CF"},{43,"PETG-GF"},{44,"PPS-CF"},
  {45,"PETG Translucent"},{46,"PPS-GF"},{47,"PVA"},{48,"TPU-AERO 64D"},
  {49,"TPU-Aero"},{50,"TPU 95A-HF"}
};
static const char* const COLORS[] = {
  "Unknown","White","Black","Light Blue Gray","Neon Green","Mint Green",
  "Royal Blue","Light Magenta","Lemon Yellow","Forest Green","Light Sky Blue",
  "Ultramarine Blue","Lavender","Lime Yellow","Cobalt Blue","Sky Blue","Violet",
  "Coral Pink","Bright Red","Cream White","Blue Gray","Dark Brown","Khaki Beige",
  "Orange","Ochre"
};
// QIDI Plus4 material IDs map to filaN in SpoolmanScale's official
// plus4_officiall_filas_list.cfg. Zero values mean that the profile has no
// configured box temperature range.
struct QidiTemps { uint16_t nozzleMin, nozzleMax, boxMin, boxMax; };
static const QidiTemps PLUS4_TEMPS[51] = {
  {}, {190,240,0,0}, {190,240,0,0}, {190,240,0,0}, {190,240,0,0},
  {210,250,0,0}, {190,240,0,45}, {190,240,0,0}, {190,230,0,0}, {}, {},
  {240,280,0,45}, {240,280,0,45}, {240,280,0,45}, {240,280,0,45},
  {}, {}, {}, {240,280,0,45}, {240,280,0,45}, {}, {}, {},
  {260,300,0,55}, {260,300,0,65}, {300,320,0,65}, {}, {}, {},
  {300,320,0,65}, {300,320,0,65}, {260,280,0,65}, {260,280,0,65},
  {260,280,0,50}, {}, {}, {280,320,0,65}, {280,320,0,50},
  {240,280,0,45}, {240,275,0,45}, {220,270,0,45}, {}, {},
  {300,350,0,65}, {240,280,0,45}, {}, {210,250,0,50}, {},
  {200,250,0,0}, {200,250,0,0}
};

template <size_t N>
void copyText(char (&dest)[N], const char* src) {
  if (!src) { dest[0] = '\0'; return; }
  size_t i = 0;
  for (; i + 1 < N && src[i]; ++i) dest[i] = src[i];
  dest[i] = '\0';
}

bool copyScalar(JsonVariantConst value, char* out, size_t capacity) {
  if (!capacity || value.isNull()) return true;
  if (value.is<const char*>()) {
    const char* src = value.as<const char*>();
    if (!src) return true;
    size_t n = strlen(src);
    if (n >= capacity) return false;
    memcpy(out, src, n + 1);
    return true;
  }
  if (value.is<int>() || value.is<unsigned long>() || value.is<float>() || value.is<double>()) {
    char tmp[32];
    size_t n = serializeJson(value, tmp, sizeof(tmp));
    if (!n || n >= capacity) return false;
    memcpy(out, tmp, n);
    out[n] = '\0';
    return true;
  }
  return false;
}

bool normalizeHex(const char* input, char (&output)[10]) {
  if (!input || !input[0]) return true;
  const char* p = input[0] == '#' ? input + 1 : input;
  size_t n = strlen(p);
  if (n != 6 && n != 8) return false;
  output[0] = '#';
  for (size_t i = 0; i < n; ++i) {
    if (!isxdigit(static_cast<unsigned char>(p[i]))) return false;
    output[i + 1] = static_cast<char>(toupper(static_cast<unsigned char>(p[i])));
  }
  output[n + 1] = '\0';
  return true;
}

bool validNumberText(const char* text, bool allowDecimal) {
  if (!text || !text[0]) return true;
  bool digit = false;
  bool decimal = false;
  for (const char* p = text; *p; ++p) {
    if (isdigit(static_cast<unsigned char>(*p))) { digit = true; continue; }
    if (allowDecimal && (*p == '.' || *p == ',') && !decimal) { decimal = true; continue; }
    return false;
  }
  return digit;
}

template <size_t N>
MaterialCatalog catalog(const MaterialIdName (&items)[N]) {
  static_assert(N <= UINT8_MAX, "Too many entries for a picker index");
  return {items, static_cast<uint8_t>(N)};
}

} // namespace

MaterialCatalog materialCatalog(TagFormat format, QidiModel model) {
  if (format == TagFormat::OpenSpoolNtag) return catalog(OPEN_SPOOL_MATERIALS);
  if (format != TagFormat::QidiMifareClassic) return {nullptr, 0};
  const MaterialCatalog imported = qidiCfgMaterialCatalog();
  if (imported.count) return imported;
  // V4.2.1 shares the Plus 4 catalog for Max 4.
  return model == QidiModel::Q2 ? catalog(Q2_MATERIALS) : catalog(PLUS4_MATERIALS);
}

VariantCatalog variantCatalog(TagFormat format, OpenSpoolTier tier) {
  if (format != TagFormat::OpenSpoolNtag ||
      (tier != OpenSpoolTier::Standard && tier != OpenSpoolTier::Extended))
    return {nullptr, 0};
  return {OPEN_SPOOL_VARIANTS, sizeof(OPEN_SPOOL_VARIANTS) / sizeof(*OPEN_SPOOL_VARIANTS)};
}

const char* qidiMaterialName(QidiModel model, uint8_t id) {
  if (const auto* item = qidiCfgMaterial(id)) return item->name;
  const auto choices = materialCatalog(TagFormat::QidiMifareClassic, model);
  for (uint8_t i = 0; i < choices.count; ++i)
    if (choices.items[i].id == id) return choices.items[i].name;
  return nullptr;
}

const char* qidiColorName(uint8_t id) {
  if (qidiCfgUsingCustom()) return qidiCfgColor(id) ? COLORS[id] : nullptr;
  return id < sizeof(COLORS) / sizeof(COLORS[0]) ? COLORS[id] : nullptr;
}

const char* qidiManufacturerName(uint8_t id) {
  if (const auto* item = qidiCfgVendor(id)) return item->name;
  if (id == 0) return "Generic";
  if (id == 1) return "QIDI";
  return nullptr;
}

DecodeError decodeQidiBlock4(const uint8_t* block, size_t length,
                             QidiModel model, TagRecord* out) {
  if (!block || !out) return DecodeError::NullInput;
  if (length < 16) return DecodeError::TooShort;
  TagRecord result{};
  result.format = TagFormat::QidiMifareClassic;
  result.qidiModel = model;
  result.hasQidiIds = true;
  result.qidiMaterialId = block[0];
  result.qidiColorId = block[1];
  result.qidiManufacturerId = block[2];
  if (const auto* imported = qidiCfgMaterial(block[0])) {
    result.qidiNozzleMin = imported->nozzleMin; result.qidiNozzleMax = imported->nozzleMax;
    result.qidiBoxMin = imported->boxMin; result.qidiBoxMax = imported->boxMax;
  } else if (!qidiCfgUsingCustom() && model != QidiModel::Q2 && block[0] < sizeof(PLUS4_TEMPS)/sizeof(PLUS4_TEMPS[0])) {
    const auto& temps = PLUS4_TEMPS[block[0]];
    result.qidiNozzleMin = temps.nozzleMin; result.qidiNozzleMax = temps.nozzleMax;
    result.qidiBoxMin = temps.boxMin; result.qidiBoxMax = temps.boxMax;
  }
  const char* material = qidiMaterialName(model, block[0]);
  if (material) copyText(result.material, material);
  const char* brand = qidiManufacturerName(block[2]);
  if (brand) copyText(result.brand, brand);
  const char* color = qidiColorName(block[1]);
  if (color) copyText(result.subtype, color);
  *out = result;
  return DecodeError::None;
}

DecodeError decodeOpenSpoolJson(const char* json, size_t length, TagRecord* out) {
  if (!json || !out) return DecodeError::NullInput;
  if (!length) return DecodeError::TooShort;
  if (length > 1024) return DecodeError::TooLarge;

  JsonDocument doc;
  if (deserializeJson(doc, json, length)) return DecodeError::InvalidJson;
  JsonObjectConst object = doc.as<JsonObjectConst>();
  if (object.isNull()) return DecodeError::InvalidJson;
  const char* protocol = object["protocol"] | "";
  if (strcmp(protocol, "openspool") != 0) return DecodeError::WrongProtocol;

  TagRecord result{};
  result.format = TagFormat::OpenSpoolNtag;
  const char* material = object["type"] | "";
  if (!material[0]) return DecodeError::MissingMaterial;
  if (strlen(material) >= sizeof(result.material)) return DecodeError::InvalidField;
  copyText(result.material, material);

  const char* brand = object["brand"] | "";
  const char* subtype = object["subtype"] | "";
  if (strlen(brand) >= sizeof(result.brand) || strlen(subtype) >= sizeof(result.subtype)) return DecodeError::InvalidField;
  copyText(result.brand, brand);
  copyText(result.subtype, subtype);
  char color[10] = {};
  const char* colorIn = object["color_hex"] | "";
  if (!normalizeHex(colorIn, color)) return DecodeError::InvalidField;
  copyText(result.colorHex, color);

  if (!copyScalar(object["alpha"], result.alpha, sizeof(result.alpha)) ||
      !copyScalar(object["min_temp"], result.minTemp, sizeof(result.minTemp)) ||
      !copyScalar(object["max_temp"], result.maxTemp, sizeof(result.maxTemp)) ||
      !copyScalar(object["bed_min_temp"], result.bedMinTemp, sizeof(result.bedMinTemp)) ||
      !copyScalar(object["bed_max_temp"], result.bedMaxTemp, sizeof(result.bedMaxTemp)) ||
      !copyScalar(object["weight"], result.weight, sizeof(result.weight)) ||
      !copyScalar(object["diameter"], result.diameter, sizeof(result.diameter))) return DecodeError::InvalidField;
  if (!validNumberText(result.minTemp, false) || !validNumberText(result.maxTemp, false) ||
      !validNumberText(result.bedMinTemp, false) || !validNumberText(result.bedMaxTemp, false) ||
      !validNumberText(result.weight, false) || !validNumberText(result.diameter, true)) return DecodeError::InvalidField;

  JsonArrayConst colors = object["additional_color_hexes"].as<JsonArrayConst>();
  if (!colors.isNull()) {
    if (colors.size() > 4) return DecodeError::InvalidField;
    for (JsonVariantConst value : colors) {
      if (!value.is<const char*>()) return DecodeError::InvalidField;
      char normalized[10] = {};
      if (!normalizeHex(value.as<const char*>(), normalized) || !normalized[0]) return DecodeError::InvalidField;
      copyText(result.additionalColorHex[result.additionalColorCount++], normalized);
    }
  }

  bool extended = result.weight[0] || result.diameter[0] || result.additionalColorCount;
  bool standard = result.subtype[0] || result.alpha[0] || result.minTemp[0] || result.maxTemp[0] || result.bedMinTemp[0] || result.bedMaxTemp[0];
  result.openSpoolTier = extended ? OpenSpoolTier::Extended : (standard ? OpenSpoolTier::Standard : OpenSpoolTier::Basic);
  *out = result;
  return DecodeError::None;
}

} // namespace boxrfid
