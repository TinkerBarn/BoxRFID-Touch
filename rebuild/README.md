# BoxRFID Touch V5.0.0

LVGL-9 touch firmware for the ESP32 CYD (ESP32-2432S028R, 320 × 240). The
firmware combines NFC tag reading and writing, Snapmaker U1 toolhead workflows,
Spoolman browsing and tag assignment, Wi-Fi setup, and the local web dashboard.

## Main workflows

- **Tag lesen:** read a tag and show its local contents without querying Spoolman.
- **Snapmaker U1:** browse toolhead assignments, look up spools and send a tag.
  Unknown Spoolman UIDs can be assigned from the available spool list or by ID.
- **Spoolman:** browse manufacturers, materials, colors and spool details, or
  search directly by spool ID. From details, assign, move or remove tag UIDs and
  send a spool to a U1 toolhead.
- **Wi-Fi:** configure the connection and choose from scanned networks.
- **Web dashboard:** view device status and tag information, capture the display,
  and upload an OTA firmware image.

## Build

The active PlatformIO project is `rebuild/platformio.ini`. Toolchain and library
versions are pinned there. Build with:

```sh
pio run -d rebuild
```

Build output is directed to the next numbered folder under
`Release/temporary-firmware-builds/`. The version shown by the firmware is set
with `BOXRFID_VERSION` in `rebuild/platformio.ini`.

## Host-side checks

From `rebuild/`, the project provides host checks for the tag record, tag writer,
screen capture, palette and QIDI parsing. Run only the checks relevant to a change.
