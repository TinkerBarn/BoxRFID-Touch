#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
BIN="${TMPDIR:-/tmp}/boxrfid-palette-test"
${CXX:-c++} -std=c++17 -Wall -Wextra -Werror \
  "$ROOT/src/i18n/i18n.cpp" "$ROOT/src/ui/palette.cpp" \
  "$ROOT/src/services/qidi_parse.cpp" "$ROOT/test/palette_test.cpp" -o "$BIN"
"$BIN"
rm -f "$BIN"
echo "palette tests passed"
