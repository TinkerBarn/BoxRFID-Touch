# Projekt-Anweisungen fuer Codex (BoxRFID-Touch)

## Architektur & Hardware
- **Zielboard:** ESP32 CYD (`esp32dev`, Plattform `espressif32@6.9.0`, Framework `arduino`, 240 MHz CPU, `partitions.csv`).
- **Display & Touch:** `bodmer/TFT_eSPI@2.5.43` + `PaulStoffregen/XPT2046_Touchscreen#v1.4` (konfiguriert ueber Build-Flags in `platformio.ini`).
- **GUI-Framework:** **LVGL 9.2.2** (`lvgl/lvgl@9.2.2`). Nutze ausschliesslich die LVGL-9-API (keine veralteten LVGL-8-Funktionen!).
- **Weitere Hardware/Libs:** `adafruit/Adafruit PN532@1.3.4` (RFID/NFC), `bblanchon/ArduinoJson@7.2.1`.

## Build- & Entwicklungsregeln
- Das aktive LVGL-9-PlatformIO-Projekt liegt im Unterordner **`rebuild/`** (`rebuild/platformio.ini`, `rebuild/src/`). Alte `.ino`-Dateien unter `source/` nicht veraendern, sofern nicht ausdruecklich angefordert.
- Fuehre nach jeder Code-Aenderung **`pio run -d rebuild`** aus, um den Build und die Compiler-Ausgabe zu pruefen.
- Wenn PlatformIO beim normalen Build mit `PermissionError` auf `~/.platformio/platforms.lock` stoppt, den Build direkt noch einmal mit dem eng begrenzten freigegebenen Zugriff ausfuehren (`sandbox_permissions: "require_escalated"`). Keine Berechtigungen an der Sperrdatei aendern und keine andere PlatformIO-Umgebung verwenden.
- Temporäre Firmware-Builds fortlaufend in zweistellig nummerierten Ordnern unter `Release/temporary-firmware-builds/` ablegen (`01`, `02`, `03` ...). Vor dem Build die nächste fortlaufende Nummer in `rebuild/platformio.ini` als `build_dir` setzen und vorhandene nummerierte Firmware niemals überschreiben.
- Nach jedem erfolgreichen Build die installierbare `firmware.bin` im jeweiligen Ordner unter `Release/temporary-firmware-builds/<Nummer>/firmware.bin` behalten. Die übrigen Build-Artefakte im Unterordner `esp32-cyd/` danach entfernen, damit nur die Firmwaredatei Speicher belegt.
- Immer die zehn neuesten nummerierten temporären Firmware-Ordner behalten. Vor dem Löschen die vorhandenen Ordner und Firmwaredateien prüfen; nur ältere nummerierte temporäre Build-Ordner löschen, niemals Release-Dateien oder andere Nutzerdaten.
- Nach jedem erfolgreichen Firmware-Build in der Antwort einen klickbaren Link zur installierbaren `firmware.bin` ausgeben und die vom PlatformIO-Build gemeldete RAM- und Flash-Auslastung jeweils in Prozent nennen (zum Beispiel: „Der PlatformIO-Build war erfolgreich: **RAM 38,0 %, Flash 99,1 %**.“).
- Achte bei LVGL-Labels darauf, nur Zeichen zu verwenden, die im eingebundenen Font enthalten sind (keine nicht unterstuetzten Sonderzeichen, die als Rechteck dargestellt werden).
- Vor jeder neuen oder geaenderten UI-Beschriftung pruefen, dass der verwendete LVGL-Font alle Zeichen einschliesslich Umlauten und Akzenten enthaelt. Fehlende Glyphen duerfen nicht als Rechteck erscheinen; fuer leere Werte eine lokalisierte Textangabe wie „Nicht angegeben“ verwenden, nie ein typografisches Ersatzzeichen.
- Alle sichtbaren Texte muessen ueber stabile IDs in `rebuild/src/i18n/i18n.h` und gleich positionierte Uebersetzungstabellen in `rebuild/src/i18n/i18n.cpp` gepflegt werden. Keine fest codierten UI-Texte in Display- oder Web-Code, damit weitere Sprachen ohne Umbau der Ansichten ergaenzt werden koennen. Neue IDs nur an die Enum-Tabelle anhaengen.
- Die Spracheinstellung wird persistent gespeichert und gilt sowohl fuer LVGL als auch fuer das Webinterface. Englisch ist die Standardeinstellung.
- Veraendere bestehende Pin- und Display-Build-Flags in `rebuild/platformio.ini` nicht ohne ausdrueckliche Rueckfrage.
