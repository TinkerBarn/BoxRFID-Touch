#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
BIN="${TMPDIR:-/tmp}/boxrfid-screen-capture-test"
${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -I "$ROOT/src" \
  "$ROOT/src/services/screen_capture.cpp" "$ROOT/test/screen_capture_test.cpp" -o "$BIN"
"$BIN"
rm -f "$BIN"
echo "screen_capture tests passed"
