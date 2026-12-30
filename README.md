# LeskaLight DMX: Firmware

Firmware für die LeskaLight-Platine V2.0 mit WEMOS LOLIN32. Bei jeder Änderung in `leskalight/` baut GitHub eine neue Version und stellt sie unter „Releases“ bereit. Das Gerät findet sie von selbst.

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

## Testablauf

Zurzeit steuert die Firmware einen Moving Head im 11-Kanal-Modus auf DMX-Adresse 113. Befehle gibt es im seriellen Monitor (115200 Baud) mit `?`.
