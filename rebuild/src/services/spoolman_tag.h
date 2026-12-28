#pragma once
#include <Arduino.h>

namespace boxrfid { namespace spoolman_tag {
enum Result { Linked, AlreadyLinked, Invalid, NetworkError, Unsupported, Conflict,
              Indeterminate, Rejected };
struct Outcome { Result result = Invalid; int http = 0; int conflictSpool = 0; int conflictFilament = 0; };
// Invoke only after an explicit user action, from a network worker.
Outcome link(const String& base, int spoolId, const char* uid, const char* format);
} }
