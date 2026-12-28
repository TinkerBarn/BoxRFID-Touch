#include "tag_writer.h"

#include <ArduinoJson.h>
#include <stdio.h>
#include <string.h>

#ifndef BOXRFID_TAG_WRITER_PURE
#include <Adafruit_PN532.h>
#endif

namespace boxrfid {
namespace {
constexpr uint8_t kNtagFirstUserPage = 4;
constexpr uint8_t kNtagLastUserPage = 129;
constexpr size_t kNtagUserCapacity = (kNtagLastUserPage - kNtagFirstUserPage + 1U) * 4U;
#ifndef BOXRFID_TAG_WRITER_PURE
constexpr uint8_t kQidiBlock = 4;
constexpr uint8_t kNtagCcPage = 3;
constexpr uint8_t kNtagCc[4] = {0xE1, 0x10, 0x3E, 0x00};
constexpr uint8_t kDefaultKeyA[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
#endif

bool hasText(const char* text) { return text && text[0]; }
template <size_t N>
bool terminated(const char (&text)[N]) { return memchr(text, '\0', N) != nullptr; }
bool recordStringsTerminated(const TagRecord& rec) {
  return terminated(rec.brand) && terminated(rec.material) && terminated(rec.subtype) &&
    terminated(rec.colorHex) && terminated(rec.alpha) && terminated(rec.minTemp) &&
    terminated(rec.maxTemp) && terminated(rec.bedMinTemp) && terminated(rec.bedMaxTemp) &&
    terminated(rec.weight) && terminated(rec.diameter) &&
    terminated(rec.additionalColorHex[0]) && terminated(rec.additionalColorHex[1]) &&
    terminated(rec.additionalColorHex[2]) && terminated(rec.additionalColorHex[3]);
}

bool validColor(const char* color) {
  if (!hasText(color)) return false;
  size_t at = color[0] == '#' ? 1U : 0U;
  size_t count = strlen(color + at);
  if (count != 6 && count != 8) return false;
  for (size_t i = at; color[i]; ++i) {
    char c = color[i];
    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) return false;
  }
  return true;
}

bool normalizeColor(const char* color, char (&out)[10]) {
  if (!validColor(color)) return false;
  if (!hasText(color)) { out[0] = '\0'; return true; }
  const char* p = color[0] == '#' ? color + 1 : color;
  out[0] = '#';
  size_t i = 0;
  for (; p[i] && i < 8; ++i) {
    char c = p[i];
    out[i + 1] = (c >= 'a' && c <= 'f') ? static_cast<char>(c - 'a' + 'A') : c;
  }
  out[i + 1] = '\0';
  return true;
}

bool appendColorArray(JsonDocument& doc, const TagRecord& rec) {
  if (rec.additionalColorCount > 4) return false;
  if (!rec.additionalColorCount) return true;
  JsonArray colors = doc["additional_color_hexes"].to<JsonArray>();
  for (uint8_t i = 0; i < rec.additionalColorCount; ++i) {
    char normalized[10] = {};
    if (!normalizeColor(rec.additionalColorHex[i], normalized) || !normalized[0]) return false;
    colors.add(normalized);
  }
  return true;
}

bool addOptionalNumbers(JsonDocument& doc, const TagRecord& rec, OpenSpoolTier tier) {
  if (tier >= OpenSpoolTier::Standard) {
    if (hasText(rec.subtype)) doc["subtype"] = rec.subtype;
    if (hasText(rec.alpha)) doc["alpha"] = rec.alpha;
    if (hasText(rec.minTemp)) doc["min_temp"] = rec.minTemp;
    if (hasText(rec.maxTemp)) doc["max_temp"] = rec.maxTemp;
    if (hasText(rec.bedMinTemp)) doc["bed_min_temp"] = rec.bedMinTemp;
    if (hasText(rec.bedMaxTemp)) doc["bed_max_temp"] = rec.bedMaxTemp;
  }
  if (tier >= OpenSpoolTier::Extended) {
    if (hasText(rec.weight)) doc["weight"] = rec.weight;
    if (hasText(rec.diameter)) doc["diameter"] = rec.diameter;
    return appendColorArray(doc, rec);
  }
  return true;
}

bool hasStandardFields(const TagRecord& rec) {
  return hasText(rec.subtype) || hasText(rec.alpha) || hasText(rec.minTemp) ||
    hasText(rec.maxTemp) || hasText(rec.bedMinTemp) || hasText(rec.bedMaxTemp);
}

bool hasExtendedFields(const TagRecord& rec) {
  return hasText(rec.weight) || hasText(rec.diameter) || rec.additionalColorCount;
}

#ifndef BOXRFID_TAG_WRITER_PURE
bool readPage(Adafruit_PN532& reader, uint8_t page, uint8_t* data) {
  for (uint8_t attempt = 0; attempt < 5; ++attempt) {
    if (reader.ntag2xx_ReadPage(page, data)) return true;
    delay(10);
  }
  return false;
}

bool writePage(Adafruit_PN532& reader, uint8_t page, const uint8_t* data) {
  uint8_t copy[4];
  memcpy(copy, data, sizeof(copy));
  for (uint8_t attempt = 0; attempt < 5; ++attempt) {
    if (reader.ntag2xx_WritePage(page, copy)) return true;
    delay(10);
  }
  return false;
}

WriteResult writeQidi(Adafruit_PN532& reader, const uint8_t* uid, uint8_t uidLength,
                      const TagRecord& record) {
  WriteResult result;
  if (uidLength != 4) { result.error = WriteError::InvalidUidLength; return result; }
  uint8_t block[16];
  result.error = buildQidiBlock4(record, block, sizeof(block));
  if (!result.ok()) return result;
  if (!reader.mifareclassic_AuthenticateBlock(const_cast<uint8_t*>(uid), uidLength,
                                               kQidiBlock, 0, const_cast<uint8_t*>(kDefaultKeyA))) {
    result.error = WriteError::AuthenticationFailed; return result;
  }
  if (!reader.mifareclassic_WriteDataBlock(kQidiBlock, block)) {
    result.error = WriteError::WriteFailed; return result;
  }
  uint8_t verify[16];
  if (!reader.mifareclassic_ReadDataBlock(kQidiBlock, verify)) {
    result.error = WriteError::ReadFailed; return result;
  }
  if (memcmp(block, verify, sizeof(block)) != 0) {
    result.error = WriteError::VerifyFailed; return result;
  }
  result.payloadBytes = sizeof(block);
  return result;
}

WriteResult writeOpenSpool(Adafruit_PN532& reader, const uint8_t* uid, uint8_t uidLength,
                           OpenSpoolTier tier, const TagRecord& record) {
  WriteResult result;
  if (uidLength != 7 && uidLength != 10) { result.error = WriteError::InvalidUidLength; return result; }
  uint8_t cc[4];
  if (!readPage(reader, kNtagCcPage, cc)) { result.error = WriteError::ReadFailed; return result; }
  if (memcmp(cc, kNtagCc, sizeof(kNtagCc)) != 0) { result.error = WriteError::UnsupportedTag; return result; }

  char json[512]; size_t jsonLength = 0;
  result.error = buildOpenSpoolJson(record, tier, json, sizeof(json), &jsonLength);
  if (!result.ok()) return result;
  uint8_t ndef[kNtagUserCapacity]; size_t ndefLength = 0;
  result.error = buildOpenSpoolNdef(json, jsonLength, ndef, sizeof(ndef), &ndefLength);
  if (!result.ok()) return result;
  size_t paddedLength = (ndefLength + 3U) & ~static_cast<size_t>(3U);
  size_t pageCount = paddedLength / 4U;
  if (!pageCount || pageCount > (kNtagLastUserPage - kNtagFirstUserPage + 1U)) {
    result.error = WriteError::NdefTooLarge; return result;
  }

  uint8_t page[4];
  for (size_t i = 0; i < pageCount; ++i) {
    for (size_t b = 0; b < sizeof(page); ++b) {
      size_t offset = i * 4U + b;
      page[b] = offset < ndefLength ? ndef[offset] : 0;
    }
    if (!writePage(reader, static_cast<uint8_t>(kNtagFirstUserPage + i), page)) {
      result.error = WriteError::WriteFailed; return result;
    }
    ++result.pagesWritten;
    delay(2);
  }
  uint8_t verify[kNtagUserCapacity];
  for (size_t i = 0; i < pageCount; ++i) {
    if (!readPage(reader, static_cast<uint8_t>(kNtagFirstUserPage + i), verify + i * 4U)) {
      result.error = WriteError::ReadFailed; return result;
    }
  }
  if (memcmp(ndef, verify, ndefLength) != 0) { result.error = WriteError::VerifyFailed; return result; }
  result.payloadBytes = ndefLength;
  return result;
}
#endif

} // namespace

WriteError buildQidiBlock4(const TagRecord& record, uint8_t* out, size_t capacity) {
  if (!out) return WriteError::NullInput;
  if (capacity < 16) return WriteError::InvalidRecord;
  if (record.format != TagFormat::QidiMifareClassic || !record.hasQidiIds) return WriteError::FormatMismatch;
  memset(out, 0, 16);
  out[0] = record.qidiMaterialId;
  out[1] = record.qidiColorId;
  out[2] = record.qidiManufacturerId;
  return WriteError::None;
}

WriteError buildOpenSpoolJson(const TagRecord& record, OpenSpoolTier tier,
                              char* out, size_t capacity, size_t* length) {
  if (!out || !length) return WriteError::NullInput;
  *length = 0;
  if (record.format != TagFormat::OpenSpoolNtag) return WriteError::FormatMismatch;
  if (!recordStringsTerminated(record)) return WriteError::InvalidRecord;
  if (tier == OpenSpoolTier::Unknown || tier > OpenSpoolTier::Extended ||
      !hasText(record.material) || !validColor(record.colorHex) ||
      (tier < OpenSpoolTier::Standard && hasStandardFields(record)) ||
      (tier < OpenSpoolTier::Extended && hasExtendedFields(record)) ||
      record.additionalColorCount > 4) return WriteError::InvalidRecord;

  JsonDocument doc;
  doc["protocol"] = "openspool";
  doc["version"] = "1.0";
  doc["type"] = record.material;
  if (hasText(record.colorHex)) {
    char normalizedColor[10] = {};
    if (!normalizeColor(record.colorHex, normalizedColor)) return WriteError::InvalidRecord;
    doc["color_hex"] = normalizedColor;
  }
  if (hasText(record.brand)) doc["brand"] = record.brand;
  if (!addOptionalNumbers(doc, record, tier)) return WriteError::InvalidRecord;
  size_t bytes = measureJson(doc);
  if (bytes >= capacity) return WriteError::JsonTooLarge;
  *length = serializeJson(doc, out, capacity);
  return *length == bytes ? WriteError::None : WriteError::JsonTooLarge;
}

WriteError buildOpenSpoolNdef(const char* json, size_t jsonLength,
                              uint8_t* out, size_t capacity, size_t* length) {
  if (!json || !out || !length) return WriteError::NullInput;
  *length = 0;
  if (!jsonLength || jsonLength > 0xFFFFFFFFUL) return WriteError::InvalidRecord;
  constexpr char mime[] = "application/json";
  constexpr size_t mimeLength = sizeof(mime) - 1U;
  bool shortRecord = jsonLength <= 255;
  size_t recordLength = 2U + (shortRecord ? 1U : 4U) + mimeLength + jsonLength;
  bool shortTlv = recordLength <= 254;
  size_t total = 1U + (shortTlv ? 1U : 3U) + recordLength + 1U;
  if (total > capacity || total > kNtagUserCapacity) return WriteError::NdefTooLarge;
  size_t pos = 0;
  out[pos++] = 0x03;
  if (shortTlv) out[pos++] = static_cast<uint8_t>(recordLength);
  else { out[pos++] = 0xFF; out[pos++] = static_cast<uint8_t>(recordLength >> 8); out[pos++] = static_cast<uint8_t>(recordLength); }
  out[pos++] = shortRecord ? 0xD2 : 0xC2;
  out[pos++] = static_cast<uint8_t>(mimeLength);
  if (shortRecord) out[pos++] = static_cast<uint8_t>(jsonLength);
  else { out[pos++] = static_cast<uint8_t>(jsonLength >> 24); out[pos++] = static_cast<uint8_t>(jsonLength >> 16); out[pos++] = static_cast<uint8_t>(jsonLength >> 8); out[pos++] = static_cast<uint8_t>(jsonLength); }
  memcpy(out + pos, mime, mimeLength); pos += mimeLength;
  memcpy(out + pos, json, jsonLength); pos += jsonLength;
  out[pos++] = 0xFE;
  *length = pos;
  return WriteError::None;
}

WriteResult writeTag(Adafruit_PN532& reader, const uint8_t* uid, uint8_t uidLength,
                     TagFormat format, OpenSpoolTier tier, const TagRecord& record) {
  if (!uid) {
    WriteResult result;
    result.error = WriteError::NullInput;
    return result;
  }
  if (record.format != format) {
    WriteResult result;
    result.error = WriteError::FormatMismatch;
    return result;
  }
#ifndef BOXRFID_TAG_WRITER_PURE
  if (format == TagFormat::QidiMifareClassic) return writeQidi(reader, uid, uidLength, record);
  if (format == TagFormat::OpenSpoolNtag) return writeOpenSpool(reader, uid, uidLength, tier, record);
#else
  (void)reader; (void)uidLength; (void)tier;
#endif
  WriteResult result;
  result.error = WriteError::FormatMismatch;
  return result;
}

} // namespace boxrfid
