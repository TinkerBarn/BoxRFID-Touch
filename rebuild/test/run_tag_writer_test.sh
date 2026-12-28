#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
ARDUINOJSON="$ROOT/.pio/libdeps/esp32-cyd/ArduinoJson/src"
if [ ! -d "$ARDUINOJSON" ]; then
  echo "ArduinoJson missing. Run 'pio run' in rebuild first." >&2
  exit 2
fi
BIN="${TMPDIR:-/tmp}/boxrfid-tag-writer-test"
${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -DBOXRFID_TAG_WRITER_PURE \
  -I "$ARDUINOJSON" "$ROOT/src/services/tag_writer.cpp" \
  "$ROOT/test/tag_writer_test.cpp" -ffunction-sections -fdata-sections \
  -Wl,-dead_strip -o "$BIN"
"$BIN"
rm -f "$BIN"
echo "tag_writer tests passed"
