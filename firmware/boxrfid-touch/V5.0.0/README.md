# BoxRFID-Touch V5.0.0 firmware package

Application image prepared from temporary firmware build **92** using the pinned PlatformIO environment in `rebuild/platformio.ini`.

| File | Use | Flash offset |
| --- | --- | ---: |
| `bootloader.bin` | ESP32 bootloader | `0x1000` |
| `partitions.bin` | V5.0.0 partition table | `0x8000` |
| `boot_app0.bin` | Arduino ESP32 OTA metadata | `0xe000` |
| `application.bin` | Application image; use this file for later device web updates | `0x10000` |

`partitions.bin` matches `rebuild/partitions.csv`. Verify package files with `SHA256SUMS` before installation.

For the first installation of V5.0.0, use the USB Web Installer. Once V5.0.0 is running, later application updates can be uploaded in the device web interface over Wi-Fi.
