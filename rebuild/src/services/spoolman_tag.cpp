#include "spoolman_tag.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClient.h>

namespace boxrfid { namespace spoolman_tag {
namespace {
bool normalize(const char* input, char (&out)[65]) {
  size_t n = 0;
  if (!input) return false;
  while (*input) {
    char c = *input++;
    if (c == ':' || c == '-' || c == ' ') continue;
    if (c >= 'a' && c <= 'f') c -= 'a' - 'A';
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F')) || n >= 64) return false;
    out[n++] = c;
  }
  out[n] = 0;
  return n >= 8 && !(n & 1);
}
bool legacyContains(JsonVariantConst field, const char* wanted, bool& valid) {
  if (field.isNull()) return false;
  if (!field.is<const char*>()) { valid = false; return false; }
  String list = field.as<const char*>();
  if (list.startsWith("\"")) {
    JsonDocument decoded;
    if (deserializeJson(decoded, list) || !decoded.is<const char*>()) { valid = false; return false; }
    list = decoded.as<const char*>();
  }
  int start = 0;
  while (start < int(list.length())) {
    int end = list.indexOf(',', start); if (end < 0) end = list.length();
    String item = list.substring(start, end); item.trim();
    char normalized[65] = {};
    if (item.length() && !normalize(item.c_str(), normalized)) { valid = false; return false; }
    // Some Paxx12/QIDI installations pad a 4-byte UID to 16 hex digits.
    // It may be a different UID, so require manual resolution rather than guessing.
    if (strlen(wanted) == 8 && strlen(normalized) == 16 && !strncmp(normalized, wanted, 8)) {
      valid = false; return false;
    }
    if (item.length() && !strcmp(normalized, wanted)) return true;
    start = end + 1;
  }
  return false;
}
}
Outcome link(const String& base, int spoolId, const char* uid, const char* format) {
  Outcome out; char normalized[65] = {};
  if (spoolId <= 0 || !normalize(uid, normalized) || !base.startsWith("http://") ||
      base.indexOf('@') >= 0 || base.indexOf('#') >= 0 || base.indexOf(' ') >= 0) return out;
  size_t uidLength = strlen(normalized);
  if (uidLength != 8 && uidLength != 14 && uidLength != 20) return out;
  String root = base; while (root.endsWith("/")) root.remove(root.length()-1);
  WiFiClient client; HTTPClient http; http.setTimeout(5000);
  if (!http.begin(client, root + "/api/v1/tag/reader")) { out.result = NetworkError; return out; }
  out.http = http.GET(); http.end();
  if (out.http == 404) { out.result = Unsupported; return out; }
  if (out.http != 200) { out.result = NetworkError; return out; }
  // Read every spool, including archived spools, before linking. If the server
  // cannot provide an unambiguous inventory, never proceed with a write.
  if (!http.begin(client, root + "/api/v1/spool?allow_archived=true")) { out.result = NetworkError; return out; }
  const char* headers[] = {"x-total-count"};
  http.collectHeaders(headers, 1);
  out.http = http.GET();
  if (out.http != 200) { http.end(); out.result = NetworkError; return out; }
  String totalHeader = http.header("x-total-count");
  char* end = nullptr;
  long total = strtol(totalHeader.c_str(), &end, 10);
  if (!totalHeader.length() || !end || *end || total < 0 || total > 2000) {
    http.end(); out.result = Indeterminate; return out;
  }
  JsonDocument filter, inventory; auto f = filter.to<JsonArray>().add<JsonObject>();
  f["id"] = true; f["extra"]["card_uids"] = true; f["extra"]["tag"] = true;
  f["tags"].to<JsonArray>().add<JsonObject>()["uid"] = true;
  auto err = deserializeJson(inventory, http.getStream(), DeserializationOption::Filter(filter)); http.end();
  if (err || !inventory.is<JsonArrayConst>() || inventory.size() != size_t(total)) { out.result = Indeterminate; return out; }
  bool alreadyLinked = false;
  for (JsonObjectConst spool : inventory.as<JsonArrayConst>()) {
    int id = spool["id"] | 0; if (id <= 0) { out.result = Indeterminate; return out; }
    bool valid = true, found = false;
    JsonVariantConst tags = spool["tags"];
    if (!tags.isNull() && !tags.is<JsonArrayConst>()) { out.result = Indeterminate; return out; }
    for (JsonObjectConst tag : tags.as<JsonArrayConst>()) {
      char other[65] = {}; const char* value = tag["uid"] | "";
      if (!normalize(value, other)) { valid = false; break; }
      if (strlen(normalized) == 8 && strlen(other) == 16 && !strncmp(other, normalized, 8)) { valid = false; break; }
      if (!strcmp(other, normalized)) found = true;
    }
    found |= legacyContains(spool["extra"]["tag"], normalized, valid);
    found |= legacyContains(spool["extra"]["card_uids"], normalized, valid);
    if (!valid) { out.result = Indeterminate; return out; }
    if (found && id != spoolId) { out.result = Conflict; out.conflictSpool = id; return out; }
    if (found && id == spoolId) alreadyLinked = true;
  }
  if (alreadyLinked) { out.result = AlreadyLinked; return out; }
  if (!http.begin(client, root + "/api/v1/spool/" + spoolId + "/tag")) { out.result = NetworkError; return out; }
  JsonDocument request; request["uid"] = normalized; if (format && *format) request["format"] = format;
  String body; serializeJson(request, body); http.addHeader("Content-Type", "application/json");
  out.http = http.POST(body);
  if (out.http == 409) {
    JsonDocument conflict; if (!deserializeJson(conflict, http.getStream())) {
      out.conflictSpool = conflict["spool_id"] | 0; out.conflictFilament = conflict["filament_id"] | 0;
    }
    out.result = Conflict;
  } else out.result = out.http == 201 ? Linked : out.http < 0 ? NetworkError : Rejected;
  http.end(); return out;
}
} }
