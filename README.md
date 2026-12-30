# LeskaLight DMX: Firmware

Firmware für die LeskaLight-Platine V2.0 mit WEMOS LOLIN32. Bei jeder Änderung in `leskalight/` baut GitHub eine neue Version und stellt sie unter „Releases“ bereit. Das Gerät findet sie von selbst.

## Bedienung

Im Browser am Handy oder PC: `http://leskalight.local`

| Bereich | Was geht |
|---|---|
| **Show** | Automatik starten, Energie, Farben und Wechsel einstellen, Blitz und Strobe auf Tastendruck, Tempo tippen |
| **Von Hand** | Lampen auswählen und Farbe, Helligkeit und Position direkt setzen |
| **Setup** | Lampen anlegen und Adressen vergeben (Patch), Lampenmodelle beschreiben (Fixture Types), Gerätestatus |

Nach dem Einschalten startet die Automatik von selbst. Sie wählt Looks passend zum Musikteil, stellt Größe, Tempo und Farben selbst ein und wechselt auf dem Taktanfang, beim Drop sofort. Steckt ein MAX9814-Mikrofon auf der Platine, gibt die Musik den Takt vor. Ohne Mikrofon gilt das getippte Tempo.

## Update installieren

Blinkt die LED auf dem LOLIN32 immer zweimal kurz, gibt es ein Update. **Pin 14 kurz mit GND verbinden**, dann lädt und installiert das Gerät die neue Version. Während des Ladens bleibt das Licht stehen, nach dem Neustart läuft es weiter.

Die neue Version läuft zuerst auf Probe. Erreicht sie das WLAN und GitHub nicht innerhalb von fünf Minuten oder geht vorher der Strom weg, startet wieder die alte.

| LED | Bedeutung |
|---|---|
| ruhiges Blinken | alles in Ordnung |
| zweimal kurz | Update verfügbar |
| schnelles Blinken | Update läuft, nicht ausschalten |

## WLAN einrichten

Ohne gespeichertes WLAN öffnet das Gerät ein eigenes Netz: **LeskaLight-Einrichtung**, Passwort `leskalight`. Damit verbinden, `http://192.168.4.1` öffnen und das WLAN eintragen. Danach ist die Statusseite unter `http://leskalight.local` erreichbar.

Die Zugangsdaten bleiben im Gerät. Findet es das WLAN zwei Minuten lang nicht, öffnet es die Einrichtung wieder.

## Erste Installation

Einmalig über USB: `leskalight-lolin32-komplett.bin` aus dem neuesten Release an Adresse `0x0` schreiben. Alternativ den Ordner `leskalight` in der Arduino-IDE öffnen, Board „WEMOS LOLIN32“, und hochladen. Die Datei `partitions.csv` im Ordner sorgt für genug Platz.

## Aufbau

| Datei | Aufgabe |
|---|---|
| `rig.h`, `standard_rig.h` | Fixture Types, Fixtures und Patch, Umrechnung in DMX-Werte |
| `takt.h`, `mikro.h` | Tempo, Schlag und Musikteil aus dem Mikrofon |
| `show.h`, `standard_show.h` | Show-Format und Automatik |
| `dmx.h` | Mischstufe und DMX-Ausgabe |
| `api.h`, `netz.h`, `seite.h` | Speichern, WLAN, Weboberfläche |
| `ArduinoJson.h` | fremde Bibliothek, MIT-Lizenz |

Die Rechenteile laufen auch am PC: `g++ -o t test/show_test.cpp && ./t`. Befehle gibt es im seriellen Monitor (115200 Baud) mit `?`.
