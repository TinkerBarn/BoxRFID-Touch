#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
ARDUINOJSON="$ROOT/.pio/libdeps/esp32-cyd/ArduinoJson/src"
if [ ! -d "$ARDUINOJSON" ]; then
  echo "ArduinoJson missing. Run 'pio run' in rebuild first." >&2
  exit 2
fi
BIN="${TMPDIR:-/tmp}/boxrfid-tag-record-test"
${CXX:-c++} -std=c++17 -Wall -Wextra -Werror -I "$ARDUINOJSON" \
  "$ROOT/src/model/tag_record.cpp" "$ROOT/src/services/qidi_parse.cpp" "$ROOT/test/tag_record_test.cpp" -o "$BIN"
"$BIN"
rm -f "$BIN"
echo "tag_record tests passed"
