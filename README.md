# BoxRFID-Touch V5.0.0

A standalone RFID/NFC reader and writer for the ESP32-2432S028R CYD with PN532. V5.0.0 is a major update: the touchscreen UI has been rebuilt with LVGL, the web interface now covers the device's key settings, and OpenSpool is supported directly alongside QIDI and Snapmaker U1 workflows. Snapmaker U1 and Spoolman are optional integrations and can each be enabled or disabled in the web interface, so the device remains useful if you use neither service.

[Open the BoxRFID-Touch Web Installer](https://tinkerbarn.github.io/BoxRFID-Touch/) · [V5.0.0 release notes](docs/releases/v5.0.0.md) · [All V5.0.0 screenshots](docs/screenshots/v5.0.0/README.md)

## Highlights

- Modernized LVGL touchscreen UI with larger, clearer controls and improved touch targets.
- Read and write supported RFID/NFC tags directly on the device.
- OpenSpool Standard support, including manufacturer, material, variant, color, temperature, and transparency fields.
- Spoolman integration: browse manufacturers, materials, colors, and spools; search by spool ID; inspect spool details; assign, move, and remove tag UID links.
- Improved Snapmaker U1 integration: inspect toolheads, choose spools by manufacturer or ID, and send spool/tag data to a selected toolhead.
- QIDI support for Q2, Plus 4, and Max 4 with QIDI Box workflows.
- Load QIDI's `officiall_filas_list.cfg` by uploading a file or fetching it directly from the configured QIDI printer.
- Web interface for Wi-Fi and device settings, integration configuration, catalog management, logs, display captures, and firmware upload.
- Enable or disable Snapmaker U1 and Spoolman integrations from the web settings; their related options are shown only when enabled.
- Snapmaker U1 and Spoolman are optional: use BoxRFID-Touch without either integration, or enable only the one you need.
- Update firmware over the local web interface after the initial V5.0.0 installation.
- Touchscreen and web interface available in **English, German, and French**.

## Installation and updates

### Initial installation or migration to V5.0.0

The first installation of V5.0.0 requires a USB data cable. This also applies when moving from the older V4.x firmware line. Open the [Web Installer](https://tinkerbarn.github.io/BoxRFID-Touch/) in Chrome or Edge, connect the CYD by USB, select **V5.0.0**, and follow the prompts. The installer writes the bootloader, partition table, and application.

Use a data-capable cable. If the board is not detected, reconnect it and hold **BOOT** while connecting.

### Later firmware updates

Once V5.0.0 is installed, upload a new application firmware file through the BoxRFID device's web interface over Wi-Fi. A USB cable is not needed for those updates. Keep the device powered and on the same network while the update completes.

## Screenshots

The following examples show the current device UI and web interface. The full set of supplied screenshots is available in the [V5.0.0 screenshot gallery](docs/screenshots/v5.0.0/README.md).

### Touchscreen

![BoxRFID home screen](docs/screenshots/v5.0.0/01-touch-home.png)

![OpenSpool tag information](docs/screenshots/v5.0.0/02-tag-read-openspool.png)

![Snapmaker U1 toolheads](docs/screenshots/v5.0.0/08-u1-toolheads-after.png)

![Spoolman manufacturer browsing](docs/screenshots/v5.0.0/09-spoolman-manufacturers.png)

![Spoolman spool details and actions](docs/screenshots/v5.0.0/12-spool-details.png)

### Web interface

![Web interface overview with firmware version](docs/screenshots/v5.0.0/20-web-overview.png)

![Web interface settings](docs/screenshots/v5.0.0/21-web-settings.png)

## Supported hardware and workflows

- **Board:** ESP32-2432S028R CYD, 320 × 240 display
- **RFID/NFC reader:** PN532 configured for I²C
- **QIDI:** QIDI Q2, Plus 4, and Max 4 with QIDI Box; MIFARE Classic tags
- **OpenSpool:** OpenSpool Standard tags
- **Snapmaker U1:** U1 toolhead workflows with compatible U1 firmware and network access
- **Spoolman:** Spoolman server reachable from the CYD over the network

### PN532 wiring

Set the PN532 module to **I²C mode** before connecting it.

```text
ESP32-2432S028R CYD    PN532
-------------------    -----
3.3V                -> VCC
GND                 -> GND
GPIO 27             -> SDA
GPIO 22             -> SCL
```

## Build the BoxRFID-Touch device

The enclosure and electronics can be assembled with the parts below. The
step-by-step photo sequence shows the wiring, mounting and finished device.

### Bill of materials

- **ESP32-2432S028R CYD**
  ([Amazon Germany](https://www.amazon.de/dp/B0CG2WQGP9) · [Amazon USA](https://www.amazon.com/dp/B0DNM4SKSJ))
- **PN532 NFC/RFID module**
  ([Amazon Germany](https://www.amazon.de/dp/B0D86CPN5J) · [Amazon USA](https://www.amazon.com/dp/B01I1J17LC))
- **Female-to-female USB-C data cable**
  ([Amazon Germany](https://www.amazon.de/dp/B0DSLNJMDR) · [Amazon USA](https://www.amazon.com/dp/B0C1X7P9K2))
- Jumper wires
- Optional USB-C switch
  ([Amazon Germany](https://www.amazon.de/dp/B0CG11Y3MD) · [Amazon USA](https://www.amazon.com/dp/B0F23RKY9Z))
- [3D-printed BoxRFID-Touch case on MakerWorld](https://makerworld.com/de/models/2518866-boxrfid-case-rfid-reader-writer-for-qidi-box#profileId-2770921)

### Assembly photos

Set the PN532 module to **I²C mode** first and connect it according to the wiring
table above. The photos show the parts, cable connections, case assembly and
the finished device.

<table align="center">
  <tr>
    <td align="center"><img src="screenshots/Electronic%20parts.jpeg" height="180" alt="Electronic parts"><br><sub>Electronic parts</sub></td>
    <td align="center"><img src="screenshots/PN532-I2C.jpeg" height="180" alt="Set PN532 to I2C mode"><br><sub>Set PN532 to I²C mode</sub></td>
    <td align="center"><img src="screenshots/Cable%20connection.jpeg" height="180" alt="Connect the cables"><br><sub>Connect the cables</sub></td>
    <td align="center"><img src="screenshots/Detail%20cable.jpeg" height="180" alt="ESP32 cable detail"><br><sub>ESP32 cable detail</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="screenshots/Detail%20PN532.jpeg" height="180" alt="PN532 wiring detail"><br><sub>PN532 wiring detail</sub></td>
    <td align="center"><img src="screenshots/Place%20PN532.jpeg" height="180" alt="Place the PN532"><br><sub>Place the PN532</sub></td>
    <td align="center"><img src="screenshots/Mount%20CYD.jpeg" height="180" alt="Mount the CYD"><br><sub>Mount the CYD</sub></td>
    <td align="center"><img src="screenshots/Close%20Case.jpeg" height="180" alt="Close the case"><br><sub>Close the case</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="screenshots/Front.jpeg" height="180" alt="Finished device front"><br><sub>Front</sub></td>
    <td align="center"><img src="screenshots/Back.jpeg" height="180" alt="Finished device back"><br><sub>Back</sub></td>
    <td align="center"><img src="screenshots/Side.jpeg" height="180" alt="Finished device side"><br><sub>Side</sub></td>
    <td align="center"><img src="screenshots/Mounted.jpeg" height="180" alt="Mounted device"><br><sub>Mounted device</sub></td>
  </tr>
</table>

The complete set of build and device photos is in the [`screenshots/`](screenshots/)
folder.

## Firmware files

- [V5.0.0 Web Installer package](firmware/boxrfid-touch/V5.0.0/README.md)
- [V5.0.0 release notes](docs/releases/v5.0.0.md)
- [Firmware matrix](docs/firmware-matrix.md)
- [Version history](docs/version-history.md)

## Build from source

The active LVGL 9 PlatformIO project is in `rebuild/`. Toolchain and library versions are pinned in `rebuild/platformio.ini`.

```sh
pio run -d rebuild
```

See [rebuild/README.md](rebuild/README.md) for project notes.

## Related project

If you need a Windows desktop program, see [BoxRFID](https://github.com/TinkerBarn/BoxRFID).

## Acknowledgements

V5.0.0 was inspired by the excellent [SpoolmanScale project](https://github.com/Niko11111/SpoolmanScale), especially its thoughtful touchscreen experience and Spoolman workflows. A big thank you to [Niko (@Niko11111)](https://github.com/Niko11111) for creating and sharing the project. See also the [SpoolmanScale documentation](https://niko11111.github.io/SpoolmanScale-Docs/).

## License

CC BY-NC-SA 4.0
