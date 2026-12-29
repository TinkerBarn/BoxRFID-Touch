#include "i18n.h"

namespace boxrfid {
namespace i18n {
namespace {

constexpr size_t kKeyCount = static_cast<size_t>(Key::Count);

// Keep arrays aligned with Key's explicit, append-only numeric IDs. An empty
// entry means that this locale should use the English fallback.
const char* const kGerman[kKeyCount] = {
  "BoxRFID", "Übersicht", "Tag lesen", "Tag schreiben", "U1 Toolheads",
  "Spoolman", "System", "FILAMENT CONTROL", "Alles im Blick.",
  "Tags lesen, beschreiben und an den Snapmaker U1 senden.", "Scan öffnen",
  "QIDI und OpenSpool automatisch erkennen und Daten prüfen.",
  "QIDI, OpenSpool Standard und Extended.", "Der Schreibablauf ist noch nicht verfügbar. Es wird kein Tag beschrieben.",
  "Zielformat", "Datenquelle", "Tagdaten an einen Snapmaker U1 Toolhead senden.",
  "Die Zuordnung zu den vier Druckköpfen ist in dieser Version noch nicht verfügbar.",
  "Toolhead A1", "Toolhead A2", "Toolhead A3", "Toolhead A4",
  "Spoolman-Daten sollen später als Quelle für QIDI- und OpenSpool-Tags dienen.",
  "Die Spulenauswahl ist in dieser Version noch nicht verfügbar.",
  "Server prüfen", "Tagdaten nutzen", "Gerät", "WLAN",
  "WLAN einrichten, Status prüfen und Firmware aktualisieren.", "WLAN einrichten",
  "WARTUNG", "Firmware", "Lokale .bin-Firmwaredatei installieren. Das Gerät startet danach neu.",
  "Firmwaredatei", "Firmware installieren", "Verbindungen", "WLAN verbunden",
  "WLAN Setup", "PN532 bereit", "PN532 nicht gefunden", "Gerät bereit", "PN532 prüfen",
  "WLAN einrichten", "BEREIT ZUM SCANNEN", "Tag an den Leser halten",
  "Der Scan wartet bis zu fünf Sekunden auf einen Tag.", "Scan starten",
  "Tag wird gesucht. Bitte an den PN532 halten ...", "Tag erkannt und Daten gelesen.",
  "Scan fehlgeschlagen.", "Erkannte Tagdaten", "Erkannt", "UID", "Format",
  "Hersteller", "Material", "Variante", "Farbe", "Nicht angegeben",
  "Kein Tag erkannt", "PN532 nicht bereit", "Firmware wird übertragen ...",
  "Upload: %u %%", "Verbindung beim Firmwareupload verloren.",
  "Firmwareupdate fehlgeschlagen.", "Firmware übertragen; Gerät startet neu.",
  "IN PLANUNG", "In Planung", "Wird später verbunden", "QIDI",
  "OpenSpool Standard", "OpenSpool Extended", "Lesen", "Schreiben", "Bestätigen",
  "Abbrechen", "Fortschritt", "Zurück", "WLAN-Name (SSID)", "Passwort",
  "Speichern und verbinden", "Serveradresse", "Verbindung testen", "Sprache",
  "Einstellungen", "SD-Karte", "SD-Karte verfügbar", "Keine SD-Karte erkannt",
  "Tag erfolgreich geschrieben", "Tag konnte nicht geschrieben werden.",
  "U1 senden", "Daten erfolgreich gesendet", "Senden fehlgeschlagen.",
  "Keine Druckerverbindung", "Filament ist bereits geladen. Trotzdem überschreiben?",
  "Vorschau", "Tag erkannt", "Erneut lesen", "Schließen", "Tag auflegen",
  "Material unbekannt", "Hersteller unbekannt", "Keine Farbangabe",
  "Tag erkannt. Daten nicht lesbar.", "Vorhandene Tagdaten werden ersetzt.",
  "Tag auflegen und ruhig halten.", "Geschrieben und geprüft.",
  "Schreibfehler %u. Tag und Format prüfen.", "Keine", "Tag kopieren",
  "Automatik: EIN", "Automatik: AUS", "k.A.", "Material-ID",
  "Farb-ID", "Hersteller-ID", "Düse", "Trockenbox", "Druckbett", "Gewicht",
  "Durchmesser", "Weitere Farben", "Spulentyp", "WLAN-Details", "Empfang",
  "Tag-Rohdaten", "OpenSpool Basic", "IP-Adresse", "Transparenz",
  "QIDI-Katalog (Plus 4)",
  "Lade eine CFG-Datei hoch oder rufe sie direkt vom Drucker ab. Der Import ersetzt die QIDI-Listen auf BoxRFID.",
  "Katalog hochladen",
  "QIDI-Drucker (optional)",
  "Vom Drucker abrufen",
  "Vorgabelisten",
  "Liste durchsuchen",
  "Hinzufügen",
  "Keine Einträge gefunden.",
  "Liste auf Werkseinstellungen zurücksetzen",
  "Name",
  "Farbcode (HEX)",
  "Speichern",
  "Bearbeiten",
  "Löschen",
  "Diesen Eintrag löschen?",
  "Diese Liste zurücksetzen? Eigene Änderungen gehen verloren.",
  "Alle QIDI-Listen auf BoxRFID ersetzen?",
  "Bitte warten ...",
  "Katalog konnte nicht geladen werden.",
  "Änderung konnte nicht gespeichert werden. Eingaben prüfen.",
  "Import fehlgeschlagen. Datei oder Druckeradresse prüfen.",
  "QIDI-Katalog importiert.",
  "Liste gespeichert.",
  "Name oder ID bereits vorhanden.",
  "Name zu lang. Maximal 47 Bytes.",
  "OpenSpool",
  "Aktualisieren",
  "officiall_filas_list.cfg",
  "Liste auswählen",
  "ID",
  "Einstellungskategorien",
  "Bitte nur Zeichen verwenden, die das Display unterstützt.",
  "Gespeichert",
  "Hotspot starten",
  "Hotspot-Infos",
  "Verbindung wird aufgebaut ...",
  "Hotspot nicht verfügbar",
  "Kapazität",
  "Frei",
  "Belegt",
  "Karte erkannt. Kein lesbares FAT-Dateisystem.",
  "SD-Karte formatieren",
  "Alle Daten auf dieser Karte werden gelöscht. Karte nicht wechseln. Zum Bestätigen FORMAT eingeben.",
  "Karte prüfen und Ansicht aktualisieren.",
  "Karte formatiert.",
  "Eine Ebene höher",
  "Zurück",
  "Weiter",
  "IP, DNS-Name oder vollständige HTTP-Adresse des Druckers.",
  "Verbindung erfolgreich. Druckeradresse gespeichert.",
  "Drucker nicht erreichbar. WLAN und Adresse prüfen.",
  "Ungültige QIDI-Datei. Format und Inhalt prüfen.",
  "Die Datei darf maximal 24 KiB groß sein.",
  "Keine Datei empfangen.",
  "Nicht genug Arbeitsspeicher.",
  "Katalog konnte nicht gespeichert werden. Speicherplatz und Schreibschutz prüfen.",
  "Materialien · Farben · Hersteller",
  "Werkstand laden",
  "Bitte zuerst die Verbindung testen.",
  "HTTP-Abruf fehlgeschlagen",
  "Formatierung läuft. Karte nicht entfernen.",
  "Tag erfolgreich erstellt", "QIDI Tag", "Farbe wählen", "Farbliste", "HEX eingeben", "Minimum", "Maximum",
  "Düse min °C", "Düse max °C", "Bett min °C", "Bett max °C",
  "Düsentemperatur muss zwischen 0 und 400 °C liegen.",
  "Betttemperatur muss zwischen 0 und 130 °C liegen.",
  "Maximalwert muss mindestens dem Minimalwert entsprechen.",
  "Bitte Hersteller, Material und Farbe auswählen.",
  "Dimmen", "Tag-Informationen", "Inaktivität", "Gedimmte Helligkeit",
  "Dimmen aktivieren", "Tag Info ausblenden", "Ausblenden nach", "Nie",
  "Neu verbinden", "Hotspot starten", "Hotspot-Details",
  "Web Einstellungen", "Öffnen Sie das Webinterface für weitere Einstellungen und Funktionen",
  "Unterstützen Sie mit Ko-fi", "Firmware-Version", "Version",
  "Spule", "Tag", "Keine Spulen gefunden", "Spulen laden", "Aktualisieren",
  "Verbindung", "Spoolman-Adresse", "U1 IP-Adresse oder DNS-Name", "U1 Port", "Verbindung testen",
  "Spulen", "Spulen laden", "Zurück", "Weiter", "Spule auswählen", "Toolhead", "Aktualisieren",
  "Spule zuweisen", "Tag senden", "Gespeichert", "Bitte warten ...", "Erfolgreich", "Fehlgeschlagen",
  "Toolhead belegt. Zuweisung bestätigen?", "Keine Spulen gefunden", "Bitte eine Spule auswählen",
  "Einstellungen konnten nicht gespeichert werden", "Druckerstatus", "Spule verwenden", "Belegt: erneut tippen",
  "Tag an U1 senden", "Senden", "Kein Tag gelesen", "Tagdaten an diesen Toolhead senden?",
  "Das Touchdisplay wird gerade bedient. Bitte erneut versuchen.",
  "Für QIDI müssen Hersteller, Material und Farbe im QIDI-Katalog vorhanden sein.", "An U1 gesendet",
  "Spulen-ID eingeben", "Nach Hersteller suchen", "Material auswählen", "Farbe auswählen", "Restgewicht", "Spule auswählen",
  "Spulen-ID", "Nach Hersteller suchen", "Restgewicht", "Zurück zu Toolheads", "Spule zuweisen?", "Spulendetails", "ID suchen", "U1",
  "Spoolman wird durchsucht", "Tag in Spoolman nicht vorhanden",
  "Spoolman-Suche fehlgeschlagen", "Tag mehrfach in Spoolman gefunden",
  "Tag lesen", "Tag verwerfen", "Tag in Spoolman zuweisen", "Zuweisen ohne Verknüpfen", "Tag zuweisen",
  "Spoolman wurde aktualisiert", "Diese UID ist bereits dieser Spule zugeordnet. Entfernen und hier zuweisen?",
  "Tag nicht in Spoolman gefunden. Mit der ausgewählten Spule verknüpfen?",
  "Tag ist bereits mit dieser Spule verknüpft.", "Verknüpfung von anderer Spule hierher verschieben?",
  "Dieser Tag ist bereits einer Spule in Spoolman zugewiesen.", "Tag-Verknüpfung löschen",
  "Diese Tag-UIDs entfernen?", "Entfernen", "UID verschieben?", "Verschieben",
  "Spulen-ID suchen", "Diese Spulen-ID wurde in Spoolman nicht gefunden.",
  "Bildschirmfotos",
  "Bilder an der Titelleiste verschieben. Zum Speichern eine Aufnahme auswählen. Beim Neuladen werden alle Aufnahmen entfernt.",
  "Bildschirm abrufen",
  "PNG speichern",
  "Bild wird erfasst ...",
  "Bildschirmfoto fehlgeschlagen. Erwartet werden 320 x 240 Pixel.",
  "Serielles Protokoll",
  "Die letzten 3 KiB der seriellen Ausgabe werden angezeigt.",
  "Log aktivieren",
  "Log deaktivieren",
  "Log leeren",
  "Aktiv",
  "Inaktiv",
  "Status unbekannt",
  "Netzwerke suchen",
  "Bevorzugter Zugangspunkt (BSSID)",
  "Zugangspunkte suchen",
  "Automatisch · stärkstes Signal",
  "WLAN gespeichert. Verbindung wird hergestellt.",
  "Keine WLAN-Netze gefunden.",
  "WLAN-Anfrage fehlgeschlagen.",
  "Basic", "Standard", "Extended", "Zusatzfarbe %u"
};

const char* const kEnglish[kKeyCount] = {
  "BoxRFID", "Overview", "Read tag", "Write tag", "U1 toolheads", "Spoolman",
  "System", "FILAMENT CONTROL", "Everything in view.",
  "Read tags, write them and send data to the Snapmaker U1.", "Open scan",
  "Detect QIDI and OpenSpool automatically and inspect tag data.",
  "QIDI, OpenSpool Standard and Extended.", "Tag writing is not available yet. No tag will be written.",
  "Target format", "Data source", "Send tag data to a Snapmaker U1 toolhead.",
  "Assigning filament to the four toolheads is not available in this version.",
  "Toolhead A1", "Toolhead A2", "Toolhead A3", "Toolhead A4",
  "Spoolman data will be available as a source for QIDI and OpenSpool tags.",
  "Spool selection is not available in this version.",
  "Check server", "Use tag data", "Device", "Wi-Fi",
  "Set up Wi-Fi, check status and update firmware.", "Set up Wi-Fi", "MAINTENANCE",
  "Firmware", "Install a local .bin firmware file. The device restarts afterward.",
  "Firmware file", "Install firmware", "Connections", "Wi-Fi connected",
  "Wi-Fi setup", "PN532 ready", "PN532 not found", "Device ready", "Check PN532",
  "Set up Wi-Fi", "READY TO SCAN", "Hold a tag near the reader",
  "The scan waits up to five seconds for a tag.", "Start scan", "Searching for a tag. Hold it near the PN532 ...",
  "Tag recognized and data read.", "Scan failed.", "Recognized tag data", "Recognized",
  "UID", "Format", "Manufacturer", "Material", "Variant", "Color", "Not specified",
  "No tag found", "PN532 not ready", "Uploading firmware ...", "Upload: %u %%",
  "Connection lost during firmware upload.", "Firmware update failed.",
  "Firmware uploaded; device is restarting.", "PLANNED", "Planned", "Will be connected later",
  "QIDI", "OpenSpool Standard", "OpenSpool Extended", "Read", "Write", "Confirm",
  "Cancel", "Progress", "Back", "Wi-Fi name (SSID)", "Password", "Save and connect",
  "Server address", "Test connection", "Language", "Settings", "SD card",
  "SD card available", "No SD card found", "Tag written successfully",
  "Could not write the tag.", "Send to U1", "Data sent successfully",
  "Sending failed.", "No printer connection", "Filament is already loaded. Overwrite anyway?",
  "Preview", "Tag detected", "Read again", "Close", "Place a tag",
  "Unknown material", "Unknown brand", "No color specified",
  "Tag detected. Unable to read data.", "Existing tag data will be replaced.",
  "Place the tag and hold it still.", "Written and verified.",
  "Write error %u. Check tag and format.", "None", "Copy tag",
  "Auto: ON", "Auto: OFF", "N/A", "Material ID", "Color ID",
  "Manufacturer ID", "Nozzle", "Dry box", "Bed", "Weight", "Diameter",
  "Additional colors", "Spool type", "Wi-Fi details", "Signal", "Raw tag data",
  "OpenSpool Basic", "IP address", "Transparency",
  "QIDI catalog (Plus 4)",
  "Upload a CFG file or fetch it from the printer. Importing replaces the QIDI lists on BoxRFID.",
  "Import file",
  "QIDI printer (optional)",
  "Fetch from printer",
  "Default lists",
  "Search list",
  "Add",
  "No entries found.",
  "Restore factory list",
  "Name",
  "Color code (HEX)",
  "Save",
  "Edit",
  "Delete",
  "Delete this entry?",
  "Restore this list to factory defaults? Custom changes will be lost.",
  "Replace all QIDI lists on BoxRFID?",
  "Please wait ...",
  "Could not load catalog.",
  "Could not save changes. Check the values.",
  "Import failed. Check the file or printer address.",
  "QIDI catalog imported.",
  "List saved.",
  "Name or ID already in use.",
  "Name too long. Maximum 47 bytes.",
  "OpenSpool",
  "Refresh",
  "officiall_filas_list.cfg",
  "Choose list",
  "ID",
  "Settings categories",
  "Use only characters the display supports.",
  "Saved",
  "Start hotspot",
  "Hotspot details",
  "Connecting ...",
  "Hotspot unavailable",
  "Capacity",
  "Free",
  "Used",
  "Card detected. No readable FAT filesystem.",
  "Format SD card",
  "All data on this card will be erased. Do not swap cards. Type FORMAT to confirm.",
  "Check the card and refresh the view.",
  "Card formatted.",
  "Up one level",
  "Previous",
  "Next",
  "Printer IP, DNS name or full HTTP URL.",
  "Connected. Printer address saved.",
  "Printer unreachable. Check Wi-Fi and address.",
  "Invalid QIDI file. Check format and contents.",
  "Maximum file size is 24 KiB.",
  "No file received.",
  "Insufficient RAM.",
  "Cannot save catalog. Check free space and write protection.",
  "Materials · Colors · Manufacturers",
  "Restore defaults",
  "Test the connection first.",
  "HTTP request failed",
  "Formatting. Do not remove the card.",
  "Tag created successfully", "QIDI tag", "Choose color", "Color list", "Enter HEX", "Minimum", "Maximum",
  "Nozzle min °C", "Nozzle max °C", "Bed min °C", "Bed max °C",
  "Nozzle temperature must be between 0 and 400 °C.",
  "Bed temperature must be between 0 and 130 °C.",
  "Maximum must be at least the minimum.",
  "Select a manufacturer, material and color.",
  "Dim screen", "Tag information", "Inactivity", "Dimmed brightness",
  "Enable dimming", "Hide tag info", "Hide after", "Never",
  "Reconnect Wi-Fi", "Start hotspot", "Hotspot details",
  "Web settings", "Open the web interface for more settings and features",
  "Support with Ko-fi", "Firmware version", "Version",
  "Spool", "Tag", "No spools found", "Load spools", "Refresh",
  "Connection", "Spoolman address", "U1 IP address or DNS name", "U1 port", "Test connection",
  "Spools", "Load spools", "Previous", "Next", "Select spool", "Toolhead", "Refresh",
  "Assign spool", "Send tag", "Saved", "Please wait ...", "Success", "Failed",
  "Toolhead is occupied. Confirm assignment?", "No spools found", "Select a spool",
  "Could not save settings", "Printer status", "Use spool", "Occupied: tap again",
  "Send tag to U1", "Send", "No tag read", "Send tag data to this toolhead?",
  "The touch display is currently in use. Please try again.",
  "For QIDI, manufacturer, material and color must exist in the QIDI catalog.", "Sent to U1",
  "Enter spool ID", "Search by vendor", "Select material", "Select color", "Remaining", "Select spool",
  "Spool ID", "Search by vendor", "Remaining", "Back to toolheads", "Assign spool?", "Spool details", "Find ID", "U1",
  "Searching Spoolman", "Tag not found in Spoolman",
  "Spoolman search failed", "Tag matches multiple spools",
  "Read tag", "Discard tag", "Assign tag in Spoolman", "Assign without linking", "Assign tag",
  "Spoolman was updated", "This UID is already assigned to this spool. Remove it and assign it here?",
  "Tag not found in Spoolman. Link it to the selected spool?",
  "Tag is already linked to this spool.", "Move the link from another spool here?",
  "This tag is already assigned to a spool in Spoolman.", "Delete tag links",
  "Remove these tag UIDs?", "Remove", "Move UID?", "Move",
  "Search spool ID", "This spool ID was not found in Spoolman.",
  "Screenshots",
  "Drag the title bar to move an image. Select a capture to save it. Reloading clears all captures.",
  "Capture screen",
  "Save PNG",
  "Capturing screen ...",
  "Capture failed. Expected 320 x 240 pixels.",
  "Serial log",
  "Shows the most recent 3 KiB of serial output.",
  "Enable log",
  "Disable log",
  "Clear log",
  "Active",
  "Inactive",
  "Status unknown",
  "Scan networks",
  "Preferred access point (BSSID)",
  "Scan access points",
  "Automatic · strongest signal",
  "Wi-Fi saved. Connecting.",
  "No networks found.",
  "Wi-Fi request failed.",
  "Basic", "Standard", "Extended", "Extra color %u"
};

const char* const kFrench[kKeyCount] = {
  "BoxRFID", "Vue d'ensemble", "Lire le tag", "Écrire le tag", "Têtes U1",
  "Spoolman", "Système", "GESTION DU FILAMENT", "Tout en un coup d'oeil.",
  "Lire et écrire les tags, puis envoyer les données au Snapmaker U1.", "Lancer la lecture",
  "Détecter automatiquement les tags QIDI et OpenSpool.", "QIDI, OpenSpool Standard et Extended.",
  "L'écriture des tags n'est pas encore disponible.", "Format cible", "Source des données",
  "Envoyer les données au toolhead Snapmaker U1.", "L'affectation aux quatre têtes n'est pas encore disponible.",
  "Toolhead A1", "Toolhead A2", "Toolhead A3", "Toolhead A4",
  "Les données Spoolman pourront alimenter les tags QIDI et OpenSpool.",
  "La sélection de bobine n'est pas encore disponible.", "Vérifier le serveur", "Utiliser les données du tag",
  "Appareil", "Wi-Fi", "Configurer le Wi-Fi et mettre à jour le micrologiciel.", "Configurer le Wi-Fi",
  "MAINTENANCE", "Micrologiciel", "Installer un fichier .bin local. L'appareil redémarre ensuite.",
  "Fichier du micrologiciel", "Installer le micrologiciel", "Connexions", "Wi-Fi connecté",
  "Configuration Wi-Fi", "PN532 prêt", "PN532 introuvable", "Appareil prêt", "Vérifier le PN532",
  "Configurer le Wi-Fi", "PRÊT À LIRE", "Approchez un tag du lecteur",
  "La lecture attend un tag pendant cinq secondes au maximum.", "Lancer la lecture",
  "Recherche du tag. Approchez-le du PN532 ...", "Tag reconnu et données lues.", "Échec de la lecture.",
  "Données du tag reconnu", "Reconnu", "UID", "Format", "Fabricant", "Matériau", "Variante",
  "Couleur", "Non renseigné", "Aucun tag détecté", "PN532 non prêt", "Transfert du micrologiciel ...",
  "Transfert : %u %%", "Connexion perdue pendant le transfert.", "Échec de la mise à jour.",
  "Micrologiciel transféré ; redémarrage.", "PRÉVU", "Prévu", "Sera connecté ultérieurement",
  "QIDI", "OpenSpool Standard", "OpenSpool Extended", "Lire", "Écrire", "Confirmer", "Annuler",
  "Progression", "Retour", "Nom du Wi-Fi (SSID)", "Mot de passe", "Enregistrer et connecter",
  "Adresse du serveur", "Tester la connexion", "Langue", "Paramètres", "Carte SD", "Carte SD disponible",
  "Aucune carte SD détectée", "Tag écrit", "Impossible d'écrire le tag.", "Envoyer à U1",
  "Données envoyées", "Échec de l'envoi.", "Aucune connexion à l'imprimante",
  "Ce filament est déjà chargé. Le remplacer ?", "Aperçu", "Tag détecté", "Relire", "Fermer",
  "Présentez un tag", "Matériau inconnu", "Fabricant inconnu", "Aucune couleur indiquée",
  "Tag détecté. Données illisibles.", "Les données existantes seront remplacées.",
  "Présentez le tag sans le bouger.", "Écrit et vérifié.", "Erreur %u. Vérifiez le tag et le format.",
  "Aucune", "Copier le tag", "Automatique : OUI", "Automatique : NON",
  "N/D", "ID matériau", "ID couleur", "ID fabricant", "Buse", "Boîte de séchage",
  "Plateau", "Poids", "Diamètre", "Couleurs supplémentaires", "Type de bobine", "Détails Wi-Fi",
  "Réception", "Données brutes du tag", "OpenSpool Basic", "Adresse IP", "Transparence",
  "Catalogue QIDI (Plus 4)",
  "Envoyez un fichier CFG ou récupérez-le depuis l'imprimante. L'import remplace les listes QIDI sur BoxRFID.",
  "Importer le fichier",
  "Imprimante QIDI (facultatif)",
  "Récupérer depuis l'imprimante",
  "Listes par défaut",
  "Rechercher dans la liste",
  "Ajouter",
  "Aucune entrée trouvée.",
  "Rétablir la liste d'origine",
  "Nom",
  "Code couleur (HEX)",
  "Enregistrer",
  "Modifier",
  "Supprimer",
  "Supprimer cette entrée ?",
  "Rétablir la liste d'origine ? Vos modifications seront perdues.",
  "Remplacer toutes les listes QIDI sur BoxRFID ?",
  "Veuillez patienter ...",
  "Impossible de charger le catalogue.",
  "Échec de l'enregistrement. Vérifiez les valeurs.",
  "Échec de l'import. Vérifiez le fichier ou l'adresse de l'imprimante.",
  "Catalogue QIDI importé.",
  "Liste enregistrée.",
  "Nom ou ID déjà utilisé.",
  "Nom trop long. Maximum 47 octets.",
  "OpenSpool",
  "Actualiser",
  "officiall_filas_list.cfg",
  "Choisir une liste",
  "ID",
  "Catégories des paramètres",
  "Utilisez uniquement les caractères pris en charge par l'écran.",
  "Enregistré",
  "Démarrer le point d'accès",
  "Infos du point d'accès",
  "Connexion en cours ...",
  "Point d'accès indisponible",
  "Capacité",
  "Libre",
  "Utilisé",
  "Carte détectée. Système FAT illisible.",
  "Formater la carte SD",
  "Toutes les données de cette carte seront effacées. Ne changez pas de carte. Tapez FORMAT pour confirmer.",
  "Vérifiez la carte et actualisez la vue.",
  "Carte formatée.",
  "Dossier parent",
  "Précédent",
  "Suivant",
  "Adresse IP, nom DNS ou URL HTTP complète de l'imprimante.",
  "Connexion réussie. Adresse enregistrée.",
  "Imprimante inaccessible. Vérifiez le Wi-Fi et l'adresse.",
  "Fichier QIDI invalide. Vérifiez le format et le contenu.",
  "Taille maximale du fichier de 24 Kio.",
  "Aucun fichier reçu.",
  "Mémoire insuffisante.",
  "Enregistrement impossible. Vérifiez l'espace libre et la protection en écriture.",
  "Matériaux · Couleurs · Fabricants",
  "Rétablir les valeurs par défaut",
  "Testez la connexion d'abord.",
  "Échec de la requête HTTP",
  "Formatage en cours. Ne retirez pas la carte.",
  "Tag créé avec succès", "Tag QIDI", "Choisir la couleur", "Liste de couleurs", "Saisir HEX", "Minimum", "Maximum",
  "Buse min °C", "Buse max °C", "Plateau min °C", "Plateau max °C",
  "La température de la buse doit être entre 0 et 400 °C.",
  "La température du plateau doit être entre 0 et 130 °C.",
  "Le maximum doit être au moins égal au minimum.",
  "Choisissez un fabricant, un matériau et une couleur.",
  "Réduire la luminosité", "Informations du tag", "Inactivité", "Luminosité réduite",
  "Activer la réduction", "Masquer les infos du tag", "Masquer après", "Jamais",
  "Reconnecter le Wi-Fi", "Activer le point d’accès", "Détails du point d’accès",
  "Paramètres Web", "Ouvrez l'interface Web pour plus de paramètres et de fonctions",
  "Soutenez-nous sur Ko-fi",
  "Version du micrologiciel", "Version",
  "Bobine", "Tag", "Aucune bobine trouvée", "Charger bobines", "Actualiser",
  "Connexion", "Adresse Spoolman", "Adresse IP ou nom DNS U1", "Port U1", "Tester la connexion",
  "Bobines", "Charger les bobines", "Précédent", "Suivant", "Choisir une bobine", "Tête", "Actualiser",
  "Attribuer la bobine", "Envoyer le tag", "Enregistré", "Veuillez patienter ...", "Réussi", "Échec",
  "Tête occupée. Confirmer l'affectation ?", "Aucune bobine trouvée", "Choisissez une bobine",
  "Impossible d'enregistrer les paramètres", "État de l'imprimante", "Utiliser la bobine", "Occupé : touchez encore",
  "Envoyer le tag au U1", "Envoyer", "Aucun tag lu", "Envoyer les données à cette tête ?",
  "L'écran tactile est en cours d'utilisation. Veuillez réessayer.",
  "Pour QIDI, le fabricant, le matériau et la couleur doivent figurer dans le catalogue QIDI.", "Envoyé au U1",
  "Saisir ID bobine", "Choisir fabricant", "Choisir matériau", "Choisir couleur", "Poids restant", "Choisir bobine",
  "ID bobine", "Choisir fabricant", "Poids restant", "Retour aux têtes", "Attribuer la bobine ?", "Détails bobine", "Chercher l'ID", "U1",
  "Recherche dans Spoolman", "Tag absent de Spoolman",
  "Échec de recherche Spoolman", "Tag associé à plusieurs bobines",
  "Lire le tag", "Ignorer le tag", "Associer le tag dans Spoolman", "Attribuer sans liaison", "Associer le tag",
  "Spoolman a été mis à jour", "Cet UID est déjà associé à cette bobine. Le déplacer ici ?",
  "Tag absent de Spoolman. L'associer à cette bobine ?",
  "Le tag est déjà associé à cette bobine.", "Déplacer l'association d'une autre bobine ici ?",
  "Ce tag est déjà associé à une bobine dans Spoolman.", "Supprimer les associations de tags",
  "Supprimer ces UID de tag ?", "Supprimer", "Déplacer l'UID ?", "Déplacer",
  "Chercher ID bobine", "Cet ID de bobine est introuvable dans Spoolman.",
  "Captures d’écran",
  "Déplacez l’image par sa barre de titre. Sélectionnez une capture pour la sauvegarder. Recharger efface les captures.",
  "Capturer l’écran",
  "Enregistrer PNG",
  "Capture en cours ...",
  "Capture impossible. Taille attendue : 320 x 240 pixels.",
  "Journal série",
  "Affiche les 3 derniers Kio de la sortie série.",
  "Activer",
  "Désactiver",
  "Effacer",
  "Actif",
  "Inactif",
  "État inconnu",
  "Chercher des réseaux",
  "Point d’accès préféré (BSSID)",
  "Chercher les points d’accès",
  "Automatique · meilleur signal",
  "Wi-Fi enregistré. Connexion en cours.",
  "Aucun réseau disponible.",
  "Échec de la requête Wi-Fi.",
  "Basic", "Standard", "Extended", "Couleur %u"
};

static_assert(sizeof(kGerman) / sizeof(kGerman[0]) == kKeyCount,
              "German translation table must match Key IDs");
static_assert(sizeof(kEnglish) / sizeof(kEnglish[0]) == kKeyCount,
              "English translation table must match Key IDs");
static_assert(sizeof(kFrench) / sizeof(kFrench[0]) == kKeyCount,
              "French translation table must match Key IDs");

struct LocaleTable {
  Language language;
  const char* const* strings;
};

const LocaleTable kLocales[] = {
  {Language::German, kGerman},
  {Language::English, kEnglish},
  {Language::French, kFrench},
};

Language activeLanguage = Language::English;

const LocaleTable* findLocale(Language language) {
  for (size_t i = 0; i < sizeof(kLocales) / sizeof(kLocales[0]); ++i) {
    if (kLocales[i].language == language) return &kLocales[i];
  }
  return nullptr;
}

const char* lookup(Language language, Key key) {
  const uint16_t id = static_cast<uint16_t>(key);
  if (id == 0 || id > kKeyCount) return nullptr;
  const LocaleTable* locale = findLocale(language);
  if (!locale) return nullptr;
  const char* value = locale->strings[id - 1];
  return value && value[0] ? value : nullptr;
}

}  // namespace

void setLanguage(Language language) {
  if (findLocale(language)) activeLanguage = language;
}

Language currentLanguage() { return activeLanguage; }

const char* tr(Key key) {
  const char* value = lookup(activeLanguage, key);
  if (!value) value = lookup(Language::English, key);
  if (!value) value = lookup(Language::German, key);
  return value ? value : "?";
}

const char* webLabelName(Key key) {
  switch (key) {
#define WEB_LABEL(name) case Key::name: return #name
    WEB_LABEL(WifiSearch);
    WEB_LABEL(WifiPreferred);
    WEB_LABEL(WifiScanAp);
    WEB_LABEL(WifiAuto);
    WEB_LABEL(WifiJoining);
    WEB_LABEL(WifiEmpty);
    WEB_LABEL(WifiFailed);
    WEB_LABEL(WifiName);
    WEB_LABEL(Password);
    WEB_LABEL(SaveAndConnect);
    WEB_LABEL(LogTitle);
    WEB_LABEL(LogHelp);
    WEB_LABEL(LogEnable);
    WEB_LABEL(LogDisable);
    WEB_LABEL(LogClear);
    WEB_LABEL(LogActive);
    WEB_LABEL(LogInactive);
    WEB_LABEL(LogUnknown);
    WEB_LABEL(ShotTitle);
    WEB_LABEL(ShotHelp);
    WEB_LABEL(ShotCapture);
    WEB_LABEL(ShotSave);
    WEB_LABEL(ShotBusy);
    WEB_LABEL(ShotFailed);
    WEB_LABEL(Overview);
    WEB_LABEL(TagRead);
    WEB_LABEL(TagWrite);
    WEB_LABEL(Settings);
    WEB_LABEL(InPlan);
    WEB_LABEL(System);
    WEB_LABEL(SetupWifi);
    WEB_LABEL(Wifi);
    WEB_LABEL(IpAddress);
    WEB_LABEL(Connections);
    WEB_LABEL(Firmware);
    WEB_LABEL(FirmwareVersion);
    WEB_LABEL(FirmwareFile);
    WEB_LABEL(InstallFirmware);
    WEB_LABEL(WriteFlowPlanned);
    WEB_LABEL(U1Toolheads);
    WEB_LABEL(Spoolman);
    WEB_LABEL(Unspecified);
    WEB_LABEL(IntegrationConnection);
    WEB_LABEL(IntegrationSpoolmanUrl);
    WEB_LABEL(IntegrationU1Host);
    WEB_LABEL(IntegrationU1Port);
    WEB_LABEL(IntegrationTest);
    WEB_LABEL(IntegrationSpools);
    WEB_LABEL(IntegrationLoadSpools);
    WEB_LABEL(IntegrationPrevious);
    WEB_LABEL(IntegrationNext);
    WEB_LABEL(IntegrationChooseSpool);
    WEB_LABEL(IntegrationHead);
    WEB_LABEL(IntegrationRefresh);
    WEB_LABEL(IntegrationAssign);
    WEB_LABEL(IntegrationSendTag);
    WEB_LABEL(IntegrationSaved);
    WEB_LABEL(IntegrationWorking);
    WEB_LABEL(IntegrationSuccess);
    WEB_LABEL(IntegrationFailed);
    WEB_LABEL(IntegrationConfirm);
    WEB_LABEL(IntegrationNoSpools);
    WEB_LABEL(IntegrationNoSelection);
    WEB_LABEL(IntegrationSettingsError);
    WEB_LABEL(IntegrationPrinterState);
    WEB_LABEL(IntegrationUseSpool);
    WEB_LABEL(IntegrationNoTag);
    WEB_LABEL(IntegrationConfirmTag);
    WEB_LABEL(IntegrationTouchBusy);
    WEB_LABEL(IntegrationQidiMapping);
    WEB_LABEL(IntegrationSent);
    WEB_LABEL(IntegrationSpoolId);
    WEB_LABEL(IntegrationSearchManufacturer);
    WEB_LABEL(IntegrationRemaining);
    WEB_LABEL(IntegrationBackHeads);
    WEB_LABEL(IntegrationConfirmAssignment);
    WEB_LABEL(IntegrationSpoolDetails);
    WEB_LABEL(IntegrationSearchId);
    WEB_LABEL(TargetFormat);
    WEB_LABEL(QidiTag);
    WEB_LABEL(OpenSpoolBasic);
    WEB_LABEL(OpenSpoolStandard);
    WEB_LABEL(OpenSpoolExtended);
    WEB_LABEL(ConnectionTest);
    WEB_LABEL(Manufacturer);
    WEB_LABEL(Material);
    WEB_LABEL(Variant);
    WEB_LABEL(Color);
    WEB_LABEL(Qidi);
    WEB_LABEL(Cancel);
    WEB_LABEL(MaterialId);
    WEB_LABEL(ColorId);
    WEB_LABEL(ManufacturerId);
    WEB_LABEL(CatalogImport);
    WEB_LABEL(CatalogImportHint);
    WEB_LABEL(CatalogUpload);
    WEB_LABEL(CatalogPrinter);
    WEB_LABEL(CatalogDownload);
    WEB_LABEL(CatalogDefaults);
    WEB_LABEL(CatalogSearch);
    WEB_LABEL(CatalogAdd);
    WEB_LABEL(CatalogEmpty);
    WEB_LABEL(CatalogReset);
    WEB_LABEL(CatalogName);
    WEB_LABEL(CatalogHex);
    WEB_LABEL(CatalogSave);
    WEB_LABEL(CatalogEdit);
    WEB_LABEL(CatalogDelete);
    WEB_LABEL(CatalogDeleteConfirm);
    WEB_LABEL(CatalogResetConfirm);
    WEB_LABEL(CatalogReplace);
    WEB_LABEL(CatalogBusy);
    WEB_LABEL(CatalogFailed);
    WEB_LABEL(CatalogSaveFailed);
    WEB_LABEL(CatalogImportFailed);
    WEB_LABEL(CatalogImported);
    WEB_LABEL(CatalogSaved);
    WEB_LABEL(CatalogDuplicate);
    WEB_LABEL(CatalogTooLong);
    WEB_LABEL(CatalogOpenSpool);
    WEB_LABEL(CatalogRefresh);
    WEB_LABEL(CatalogFile);
    WEB_LABEL(CatalogKind);
    WEB_LABEL(CatalogId);
    WEB_LABEL(CatalogCategories);
    WEB_LABEL(CatalogUnsupported);
    WEB_LABEL(QidiPrinterSaved);
    WEB_LABEL(SdCard);
    WEB_LABEL(SdMissing);
    WEB_LABEL(SdAvailable);
    WEB_LABEL(SdCapacity);
    WEB_LABEL(SdFree);
    WEB_LABEL(SdUsed);
    WEB_LABEL(SdUnformatted);
    WEB_LABEL(SdFormat);
    WEB_LABEL(SdWarning);
    WEB_LABEL(SdFailure);
    WEB_LABEL(SdFormatted);
    WEB_LABEL(SdUp);
    WEB_LABEL(Previous);
    WEB_LABEL(Next);
    WEB_LABEL(QidiAddress);
    WEB_LABEL(QidiReachable);
    WEB_LABEL(QidiOffline);
    WEB_LABEL(QidiInvalid);
    WEB_LABEL(QidiLimit);
    WEB_LABEL(QidiMissing);
    WEB_LABEL(QidiMemory);
    WEB_LABEL(QidiStorage);
    WEB_LABEL(QidiCounts);
    WEB_LABEL(QidiReset);
    WEB_LABEL(QidiTestFirst);
    WEB_LABEL(QidiHttp);
    WEB_LABEL(SdWorking);
#undef WEB_LABEL
    default: return nullptr;
  }
}

Completeness checkCompleteness(Language language) {
  Completeness result = {0, 0};
  for (uint16_t id = 1; id <= kKeyCount; ++id) {
    if (lookup(language, static_cast<Key>(id))) ++result.translated;
    else ++result.missing;
  }
  return result;
}

size_t keyCount() { return kKeyCount; }

}  // namespace i18n
}  // namespace boxrfid
