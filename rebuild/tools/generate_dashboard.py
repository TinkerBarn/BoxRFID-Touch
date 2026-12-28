"""Generate a reproducible compressed dashboard in PlatformIO's build folder."""
import gzip
import io
import os
import re

Import("env")  # type: ignore[name-defined]  # supplied by PlatformIO

source = os.path.join(env.subst("$PROJECT_DIR"), "include", "BoxRfidWebDashboard.h")
build_dir = env.subst("$BUILD_DIR")
output = os.path.join(build_dir, "BoxRfidWebDashboardGzip.h")
with open(source, "rb") as f:
    content = f.read()
match = re.search(rb'R"BOXRFIDHTML\((.*?)\)BOXRFIDHTML"', content, re.DOTALL)
if not match:
    raise RuntimeError("Dashboard raw string not found in " + source)

compressed = io.BytesIO()
with gzip.GzipFile(fileobj=compressed, mode="wb", filename="", mtime=0, compresslevel=9) as f:
    f.write(match.group(1))
data = compressed.getvalue()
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
