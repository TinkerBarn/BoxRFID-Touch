"""Pack the RGBA sprite sheet into native LVGL 9 ARGB8888 descriptors.

From rebuild/:
  inkscape tools/touch-art.svg --export-filename=/tmp/art.png --export-png-color-mode=RGBA_8
  python3 tools/pack_touch_art.py /tmp/art.png
"""
import struct
import sys
import zlib
from pathlib import Path


def decode(sheet):
    offset = 8
    stream = bytearray()
    while offset < len(sheet):
        length, chunk = struct.unpack_from(">I4s", sheet, offset)
        data = sheet[offset + 8:offset + 8 + length]
        if chunk == b"IHDR":
            if struct.unpack(">IIBBBBB", data) != (96, 96, 8, 6, 0, 0, 0):
                raise ValueError("Expected 96 x 96 RGBA8 without interlacing")
        if chunk == b"IDAT":
            stream.extend(data)
        offset += length + 12
    raw = iter(zlib.decompress(stream))
    prev = bytearray(384)
    for _ in range(96):
        kind = next(raw)
        row = bytearray(384)
        for i in range(384):
            a, b, c = row[i-4], prev[i], prev[i-4] if i >= 4 else 0
            p = a + b - c
            paeth = min((a, b, c), key=lambda x: abs(p-x))
            row[i] = (next(raw) + (0, a, b, (a+b)//2, paeth)[kind]) & 255
        prev = row
        yield [struct.unpack_from(">BBBB", row, x*4) for x in range(96)]


pixels = list(decode(Path(sys.argv[1]).read_bytes()))
sprites = [("spool", 0, 0, 96, 72), ("rfid", 0, 72, 24, 24),
           ("nozzle", 24, 72, 24, 24), ("database", 48, 72, 24, 24),
           ("pencil", 72, 72, 24, 24)]
with Path("src/ui/artwork.c").open("w") as out:
    print('// Generated from tools/touch-art.svg by tools/pack_touch_art.py\n#include <lvgl.h>', file=out)
    for name, x, y, w, h in sprites:
        print(f'\nstatic const uint32_t {name}[] = {{', file=out)
        for row in pixels[y:y+h]:
            values = [f"0x{a:02x}{r:02x}{g:02x}{b:02x}" if a else '0'
                      for r,g,b,a in row[x:x+w]]
            print("  " + ",".join(values) + ",", file=out)
        print(f''' }};
const lv_image_dsc_t box_{name} = {{
    .header = {{.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_ARGB8888,
               .w = {w}, .h = {h}, .stride = {4*w}}},
    .data_size = sizeof({name}), .data = (const uint8_t *){name}
}};''', file=out)
