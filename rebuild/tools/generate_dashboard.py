"""Generate a reproducible compressed dashboard in PlatformIO's build folder."""
import gzip
import io
import os
import re

Import("env")  # type: ignore[name-defined]  # supplied by PlatformIO

source = os.path.join(env.subst("$PROJECT_DIR"), "include", "BoxRfidWebDashboard.h")
build_dir = env.subst("$BUILD_DIR")
build_number = os.path.basename(os.path.dirname(build_dir))
if build_number.isdigit():
    env.Append(CPPDEFINES=[("BOXRFID_BUILD_NUMBER", '"%s"' % build_number)])
output = os.path.join(build_dir, "BoxRfidWebDashboardGzip.h")
with open(source, "rb") as f:
    content = f.read()
match = re.search(rb'R"BOXRFIDHTML\((.*?)\)BOXRFIDHTML"', content, re.DOTALL)
if not match:
    raise RuntimeError("Dashboard raw string not found in " + source)

# Strip indentation at the start of HTML/CSS lines only. Keep JS strings
# and line terminators intact. The browser always receives a gzip stream.
markup, script = match.group(1).split(b"<script>", 1)
markup = re.sub(rb"(?m)^[ \t]+", b"", markup)
payload = markup + b"<script>" + script
try:
    from zopfli.gzip import compress
except ImportError:
    compressed = io.BytesIO()
    with gzip.GzipFile(fileobj=compressed, mode="wb", filename="", mtime=0, compresslevel=9) as f:
        f.write(payload)
    data = compressed.getvalue()
else:
    data = compress(payload, numiterations=10)
print("Dashboard: %d bytes -> %d bytes (gzip)" % (len(match.group(1)), len(data)))
lines = ["#pragma once", "#include <Arduino.h>",
         "static const uint8_t BOXRFID_WEB_DASHBOARD_GZIP[] PROGMEM = {"]
lines.extend("  " + ", ".join("0x%02x" % byte for byte in data[i:i+16]) + ","
             for i in range(0, len(data), 16))
lines.append("};")
result = ("\n".join(lines) + "\n").encode("ascii")
os.makedirs(build_dir, exist_ok=True)
if not os.path.exists(output) or open(output, "rb").read() != result:
    with open(output, "wb") as f:
        f.write(result)
env.Append(CPPPATH=[build_dir])
