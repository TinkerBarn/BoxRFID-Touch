#pragma once
#include <ArduinoJson.h>
namespace boxrfid {
bool sdContents(const String& path, unsigned offset, JsonDocument& out);
bool sdFormat(const String& confirmation);
bool sdAppendLog(const char* data, size_t length);
}
