# BoxRFID Touch auf dem 2,8-Zoll-CYD

## Bedienung

Der Startbildschirm zeigt die zwei Hauptaufgaben in der Reihenfolge **Tag lesen** und **Tag schreiben**. Die große mintfarbene Lesefläche startet beim ersten Tippen die NFC-Suche. Die Kopfzeile zeigt die Betriebsbereitschaft des NFC-Lesers und die WLAN-Verbindung. Snapmaker U1 und Spoolman öffnen jeweils eine Infoseite zum Entwicklungsstand.

Die Spule ist der visuelle Bezugspunkt vom Start bis zur Schreibvorschau. Nach dem Scan stehen Material, Hersteller und Farbname neben einer 108 × 91 Pixel großen Farbfläche mit einer Spulenillustration. Ihre Wicklungen lassen die tatsächliche Hintergrundfarbe durchscheinen. Die UID hat eine eigene Zeile. **Schließen** führt nach Hause, **Erneut lesen** startet die nächste Suche.

Bei QIDI bestimmt die Farb-ID den Katalognamen, etwa **Gelb** für ID 8. Bei OpenSpool zeigt die Fläche den ursprünglichen RGB-Wert. Der Name entspricht dem nächstgelegenen Farbton der deutsch-englischen Palette im RGB-Farbraum, etwa **Himmelblau** für `#83CEFF`. Ohne gültige Farbangabe erscheint **Keine Farbangabe**.

## Material, Variante und Farbe wählen

Unter **Tag schreiben** öffnet **Format** die vier Schreibformate. **Material** und **Farbe** öffnen jeweils eine Liste mit zwei Spalten und drei Zeilen. Die aktuelle Auswahl ist mintfarben markiert und trägt ein Häkchen. Die Pfeile unten wechseln die Seite. Ein Tipp auf einen Eintrag übernimmt den Wert und öffnet wieder die Schreibmaske. Der Pfeil oben links kehrt ohne Änderung zurück. Beim nächsten Öffnen erscheint die Seite der aktuellen Auswahl.

| Format | Materialien | Farben | Gespeicherte Werte |
| --- | ---: | ---: | --- |
| QIDI Plus 4 | 32 | 24 | Material- und Farb-ID |
| OpenSpool Basic | 15 | 39 | Materialname und RGB-Hexwert |
| OpenSpool Standard und Extended | 15 | 39 | Materialname, optionale Variante und RGB-Hexwert |

Bei OpenSpool Standard und Extended teilen sich **Material** und **Variante** eine Zeile. Die zweiteilige Variantenliste enthält Basic, Matte, SnapSpeed, Silk, Support, HF, 95A und 95A HF. **Keine** entfernt die Variante. Der gewählte Wert erscheint in der Vorschau und wird als `subtype` gespeichert. Beim Wechsel zu OpenSpool Basic bleibt die Variante im Entwurf, das Feld entfällt in der Vorschau und auf dem Tag.

Die beiden Kataloge behalten während der Sitzung jeweils eine eigene Auswahl. Die drei OpenSpool-Formate teilen sich einen Entwurf. Die Vorschau zeigt Format, Material, Farbname und bei OpenSpool den genauen Hexwert der ausgewählten Farbe. Erst **Schreiben** startet den Schreibvorgang.

## Gestaltungsregeln

- Das Raster bleibt bei 320 × 240 Pixeln im Querformat. Die Außenabstände betragen in der Regel 8 Pixel, die Schaltflächen sind mindestens 42 Pixel hoch.
- Dunkelblau staffelt Hintergrund und Auswahlflächen. Mint kennzeichnet die nächste Aktion, Gelb einen Hinweis und Korallrot einen Fehler. Aktivierbare Elemente reagieren beim Drücken sichtbar.
- Montserrat in 14 und 18 Pixeln trägt Beschriftungen und Symbole. Die fette Überschrift in 26 Pixeln stammt aus Liberation Sans Bold. Die Lizenz liegt neben der generierten Schrift in `src/ui`. Die deutschen Umlaute sind in allen Größen enthalten.
- Jede Textzeile bekommt ein eigenes Breitenbudget. Lange Felder wechseln bei Bedarf in die nächstkleinere Schrift. Restliche Überlängen laufen innerhalb ihrer Zeile. Mehrzeilige Hinweise und Aktionsflächen sind getrennt.
- Die eigenen Grafiken stammen aus `tools/touch-art.svg`. Das Skript `tools/pack_touch_art.py` beschreibt die Erzeugung der kompilierten LVGL-Bilder. Für das Bauen der Firmware sind die erzeugten Dateien bereits vorhanden.

## Referenzen

SpoolmanScale liefert die Anregung für den kompakten Verbindungsstatus, die Farbrollen und die klare Trennung zwischen Tagdaten und Aktionen. Die [Spulenansicht](https://github.com/wlodeka/Filament_HUB_Station/blob/main/screenshot/device/spool_01.png) und der [Color Analyzer](https://github.com/wlodeka/Filament_HUB_Station/blob/main/screenshot/device/color_analyzer_04.png) von Filament HUB Station verbinden Farbfläche und Messwert. Auf dem kleineren CYD erhält das Material die größte Schrift. Die UID und die sekundären Aktionen bleiben darunter erreichbar.

## Host-Renderings (320 × 240)

Diese Bilder stammen aus einem lokalen LVGL-Host-Renderer mit derselben UI-Komponente und denselben Fonts wie der Firmware-Build. U1- und Spoolman-Bilder zeigen den aktuellen Entwicklungsstand.

![Startseite](ui-previews/home.png)

![Tag lesen](ui-previews/read-idle.png)

![Tag schreiben](ui-previews/write.png)

![Variante wählen oder entfernen](ui-previews/open-variants-1.png)
![Variante HF auf der zweiten Seite](ui-previews/open-variants-2.png)
![OpenSpool Basic ohne Variantenfeld](ui-previews/write-basic.png)

![QIDI Materialauswahl mit PETG auf Seite 1](ui-previews/qidi-materials-1.png)
![QIDI Materialauswahl mit längeren Namen auf Seite 4](ui-previews/qidi-materials-4.png)
![OpenSpool Materialauswahl auf der letzten Seite](ui-previews/open-materials-3.png)

![QIDI Farbauswahl mit Gelb auf Seite 2](ui-previews/qidi-colors-2.png)
![OpenSpool Farbauswahl mit Himmelblau auf Seite 5](ui-previews/open-colors-5.png)
![OpenSpool Farbauswahl auf der letzten Seite](ui-previews/open-colors-7.png)

![Schreibvorschau](ui-previews/write-preview.png)

![OpenSpool Ergebnis](ui-previews/tag-openspool.png)

![QIDI Ergebnis](ui-previews/tag-qidi.png)

![U1 Entwicklungsstand](ui-previews/u1-planned.png)

![Spoolman Entwicklungsstand](ui-previews/spoolman-planned.png)
