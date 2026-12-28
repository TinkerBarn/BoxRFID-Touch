# BoxRFID Touch V5.0.0 firmware package

Built from the local `codex/boxrfid-lvgl-rebuild` source with the pinned
PlatformIO environment in `rebuild/platformio.ini`.

| File | Use | Flash offset |
|---|---|---:|
| `bootloader.bin` | ESP32 bootloader | `0x1000` |
| `partitions.bin` | V5.0.0 partition table | `0x8000` |
| `boot_app0.bin` | Arduino ESP32 OTA metadata | `0xe000` |
| `application.bin` | Application; also suitable for the local OTA page | `0x10000` |

`partitions.bin` matches `rebuild/partitions.csv`. Verify files against
`SHA256SUMS` before use. The repository has not been used to flash a device.
