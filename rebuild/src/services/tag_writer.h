#pragma once

#include <stddef.h>
#include <stdint.h>
#include "../model/tag_record.h"

class Adafruit_PN532;

namespace boxrfid {

enum class WriteError : uint8_t {
  None,
  NullInput,
  FormatMismatch,
  InvalidUidLength,
  InvalidRecord,
  JsonTooLarge,
  NdefTooLarge,
  UnsupportedTag,
  AuthenticationFailed,
  ReadFailed,
  WriteFailed,
  VerifyFailed,
};

struct WriteResult {
  WriteError error = WriteError::None;
  size_t payloadBytes = 0;
  uint16_t pagesWritten = 0;
  bool ok() const { return error == WriteError::None; }
};

// Pure builders, exposed so the exact wire records can be host-tested.
WriteError buildQidiBlock4(const TagRecord& record, uint8_t* out, size_t capacity);
WriteError buildOpenSpoolJson(const TagRecord& record, OpenSpoolTier tier,
                              char* out, size_t capacity, size_t* length);
WriteError buildOpenSpoolNdef(const char* json, size_t jsonLength,
                              uint8_t* out, size_t capacity, size_t* length);

// Writes to the already-read target UID. QIDI requires a 4-byte Classic UID;
// OpenSpool requires a 7- or 10-byte NTAG-compatible UID. The CC page is only
// read, never written. All OpenSpool writes and readback checks are pages 4+.
WriteResult writeTag(Adafruit_PN532& reader, const uint8_t* uid, uint8_t uidLength,
                     TagFormat format, OpenSpoolTier tier, const TagRecord& record);

} // namespace boxrfid
