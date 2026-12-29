# Firmware Matrix

This repository provides firmware for the `ESP32-2432S028R (CYD)` platform.

| Firmware line | Version | Status | Intended use | Web Installer | Firmware files |
| --- | --- | --- | --- | --- | --- |
| BoxRFID-Touch | V5.0.0 | Current release | LVGL touchscreen UI, QIDI, OpenSpool, Spoolman, Snapmaker U1, web settings and OTA update support | Yes | [`firmware/boxrfid-touch/V5.0.0/`](../firmware/boxrfid-touch/V5.0.0/) |
| BoxRFID OpenSpool Edition | V4.2.1 | Previous stable | QIDI plus OpenSpool, Snapmaker U1 sending and URL/hostname setup | Yes | `firmware/boxrfid-openspool/v4.2.1/` |
| BoxRFID OpenSpool Edition | V4.2 | Previous stable | QIDI plus OpenSpool and direct Snapmaker U1 ToolHead sending | Yes | `firmware/boxrfid-openspool/v4.2/` |
| BoxRFID OpenSpool Edition | V4.1 | Previous stable | QIDI plus OpenSpool, MicroSD backup/restore and web CFG tools | Yes | `firmware/boxrfid-openspool/v4.1/` |
| BoxRFID OpenSpool Edition | V4.0.1 | Fallback | Previous combined QIDI plus OpenSpool release | Yes | `firmware/boxrfid-openspool/v4.0.1/` |
| BoxRFID OpenSpool Edition | V3.7 | Older combined release | Earlier combined release retained for compatibility | Yes | `firmware/boxrfid-openspool/v3.7/` |
| BoxRFID-Touch | V2.1 | Stable classic | Classic QIDI-only workflow | Yes | `firmware/boxrfid-touch/v2.1/` |
| BoxRFID-Touch | V2.0 | Legacy | Older classic QIDI firmware | No | `firmware/boxrfid-touch/v2.0/` |

## Release guidance

- Choose **V5.0.0** for the current LVGL firmware with QIDI, OpenSpool, Spoolman, Snapmaker U1, the local web interface, and wireless updates after initial installation.
- The first installation of V5.0.0 requires USB. Later application updates can be uploaded through the device web interface over Wi-Fi.
- Choose V4.2.1 or an earlier release only if you need to remain on the legacy firmware line.

## Source paths

- Current LVGL source: `rebuild/`
- Legacy QIDI source: `source/boxrfid-touch/v2.1/`
- Legacy combined OpenSpool sources: `source/boxrfid-openspool/`
