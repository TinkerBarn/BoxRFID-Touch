# BoxRFID Touch LVGL rebuild: architecture and migration plan

## Current feature matrix

| Area | BoxRFID V4.2.1 / V5.1 | Rebuild status | Migration target |
|---|---|---|---|
| CYD display/touch | TFT_eSPI, XPT2046, fixed landscape | LVGL display and touch verified on device | Keep separate touch VSPI and bounded LVGL heap buffer |
| QIDI | MIFARE Classic block 4, FF key, numeric material/color/manufacturer IDs | Read plus Plus 4 name mapping | Model-aware catalog, safe write and readback |
| OpenSpool | NTAG215 NDEF JSON, standard/extended payloads | Reads NDEF, currently scans all user pages | Early stop after full TLV, model fields and write/readback |
| WLAN/Web | Local web services and configuration | AP setup, status, web scan, upload endpoint | Responsive pages backed by shared services/jobs |
| Spoolman | V5.1 native tag lookup and guarded operations | Not connected | Shared lookup/prepare/confirm service; optional backend |
| Snapmaker U1 | Moonraker host/port, sensor check and Toolhead send | Not connected | Toolhead status and guarded send from read/manual/Spoolman data |
| SD | Optional SPI SD support and backups/configs | Not connected | Optional mount, export/backup, isolated failure handling |
| Languages | Existing per-language arrays | Custom font with German glyphs; strings still inline | Stable keys, separate language resources and missing-key checks |
| Screen diagnostics | Not available in rebuild | On-demand full LVGL redraw, bounded RGB565 run-length buffer, BMP stream and browser PNG conversion | Keep one transient capture only on the CYD; do not retain images in scarce internal RAM |

## SpoolmanScale patterns to adapt

| Pattern | Adaptation for BoxRFID |
|---|---|
| Guided spool flow and explicit confirm/progress states | Use for format selection, Spoolman match and U1 assignment |
| Shared service/backend API under UI and web views | Keep domain actions independent from LVGL and HTTP rendering |
| Deferred web jobs and status polling | NFC and printer operations must not block touch or web requests |
| Central theme, reusable UI components and language keys | Build a compact 320x240 layout and keep translations out of logic |
| Separate web pages for tags, printer, config, logs and firmware | Keep page modules focused, responsive and manageable on mobile |

The SpoolmanScale source working tree is a private, uncommitted v0.9.9-private.1
reference and must remain untouched. Its WT32-SC01 Plus has 480x320 pixels and
16 MB flash. Its layouts, memory sizes and partition table do not transfer to
the CYD.

## Proposed modules

- `model/`: `TagRecord`, `TagFormat`, `WriteProfile`, `PrinterTarget`, result/error types.
- `services/`: NFC reader/writer, QIDI catalog, OpenSpool codec, Spoolman client,
  U1 client, settings, optional SD storage.
- `jobs/`: bounded asynchronous jobs for scans, writes, server calls and U1 sends.
- `ui/`: LVGL theme, navigation, home, read, write, U1, Spoolman and settings screens.
- `web/`: page assets, HTTP routes, jobs/status, OTA and settings endpoints.
- `i18n/`: stable translation keys and language resources with a documented fallback.

LVGL and web handlers submit the same typed commands. A single loop-owned NFC
service controls PN532 access. Views observe job state rather than accessing
hardware or making network requests themselves.

## Screen flow

1. Home: Read, Write, Send to U1, Spoolman; compact Wi-Fi/PN532 status.
2. Read: scan progress, decoded format and fields, then contextual write/send/link actions.
3. Write: data source, explicit target format, compact fields, preview, confirm, write and verify.
4. U1: select one of four heads, inspect current state, confirm overwrite when needed, send/result.
5. Spoolman: scan/lookup, select or link spool, preview server changes, confirm and report result.
6. Settings on touch: high-frequency/recovery settings. Detailed WLAN, Spoolman, U1,
   language, logs and firmware settings live in the web interface.

All screens are fixed 320x240 landscape layouts with no horizontal scrolling.
Touch targets should be at least 42 pixels high where the flow permits.

## Storage, flash and rollback

- NVS stores small settings and server/printer configuration.
- SD is optional and used for backups/exports when present; no core operation depends on it.
- Current two OTA application slots are 0x180000 bytes each. The current image is
  about 1.12 MB, leaving about 0.38 MB per slot. Check this budget after every feature.
- The CYD has 4 MB flash. Do not copy SpoolmanScale's 16 MB partition layout.
- Keep USB recovery installation documented and validate partition/NVS migration before
  any release. OTA must reject incomplete/oversized images and verify before reboot.

## Next implementation order

1. Split the proven hardware and app shell into modules; clean out prototype logging.
2. Share a typed TagRecord and scan job between LVGL and web; optimize OpenSpool reads
   to stop after the complete NDEF TLV.
3. Implement model-aware QIDI and OpenSpool codecs with bounds checks and readback tests.
4. Implement guided writing and confirm/readback on hardware.
5. Add U1 state/send flow, then Spoolman lookup and guarded writes.
6. Add optional SD backups, translation resource validation, settings pages and OTA hardening.

## Known verification limits

The user has verified CYD display, touch, QIDI reads, OpenSpool reads, WLAN and PN532
presence. Browser details, tag writes, Spoolman, U1, SD and OTA still need their own
device tests. QIDI ID-to-name mapping currently assumes Plus 4; Q2 and Max 4 catalogs
must be selected explicitly before claiming full model coverage.
