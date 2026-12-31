# LeskaLight DMX: Firmware

Firmware für die LeskaLight-Platine V2.0 mit WEMOS LOLIN32. Bei jeder Änderung in `leskalight/` baut GitHub eine neue Version und stellt sie unter „Releases“ bereit. Das Gerät findet sie von selbst.

## Bedienung

Im Browser am Handy oder PC: `http://leskalight.local`

| Bereich | Was geht |
|---|---|
| **Show** | Automatik starten, Energie, Farben und Wechsel einstellen, Blitz und Strobe auf Tastendruck, Tempo tippen |
| **Von Hand** | Lampen auswählen und Farbe, Helligkeit und Position direkt setzen |
| **Setup** | Lampen anlegen und Adressen vergeben (Patch), Lampenmodelle beschreiben (Fixture Types), Gerätestatus |

Nach dem Einschalten startet die Automatik von selbst. Sie wählt Looks passend zum Musikteil, stellt Größe, Tempo und Farben selbst ein und wechselt auf dem Taktanfang, beim Drop sofort. Den Takt nimmt sie von der besten Quelle, die gerade da ist: Music Assistant, Mikrofon (MAX9814), getipptes Tempo.

## Home Assistant und Music Assistant

Die Integration in `custom_components/leskalight` bringt alles nach Home Assistant und holt den Takt aus Music Assistant.

1. HACS → Benutzerdefinierte Repositories → `https://github.com/zitroaen/leskalight-dmx-firmware`, Typ „Integration“, herunterladen und Home Assistant neu starten. Ohne HACS: `leskalight-homeassistant.zip` nach `config/custom_components/leskalight` entpacken
2. Einstellungen → Geräte & Dienste → LeskaLight hinzufügen
3. In Music Assistant bei den Playern „LeskaLight“ öffnen und erlauben. Kein Pairing nötig
4. Den Takt findet die Integration selbst. Genauer wird er mit „Smart Fades“ in Music Assistant (Audio-Analyse), das braucht einen Prozessor mit AVX2

Spielt ein Player, verbindet sich LeskaLight von selbst mit ihm („Musik von: Automatisch“). Sonos braucht dafür in Music Assistant zusätzlich AirPlay. Klappt das Verbinden nicht, kommen Titel und Farben trotzdem, der Takt dann vom Mikrofon.

Voraussetzung: Home Assistant ab 2026.10, Music Assistant ab 2.10.7. Aktionen: `leskalight.play_scene`, `create_show` (KI entwirft eine Show, zum Beispiel mit Ollama), `save_show`, `delete_show`.

## Lichtpult fürs iPad

In der Seitenleiste von Home Assistant gibt es **Lichtpult**: 3D-Ansicht, Blackout, Blitz, Strobe, Looks, Farben, Tempo, Energie, Licht- und Musikregler, Titel überspringen, Karaoke mit Songtext. Unter „Momente“ liegen kurze Szenen, die auch der Songtext auslöst: Feuer, Gewitter, Himmel, Hände hoch, Feuerwerk („Feuerwerk“, „Rakete“, „explode“ …) und Blaulicht („Polizei“, „police“, „Sirene“ …).

**Energie** ist ein Regler von ruhig bis voll. Der weiße Strich zeigt, was die Automatik aus der Musik macht, der runde Knopf, was gilt. Bei „Automatisch“ lässt er sich jederzeit verschieben. Er bleibt zehn Sekunden stehen und wandert dann in etwa 50 Sekunden zurück, noch ein Tipp auf „Automatisch“ holt ihn sofort zurück. Bei „Fest“ bleibt er stehen. Pausen in der Musik beruhigen das Licht immer.

Als Vollbild-App: `http://<Home Assistant>:8123/leskalight-app` in Safari öffnen, einmal anmelden, dann Teilen → „Zum Home-Bildschirm“.

## Eigener Raum in der 3D-Ansicht

In der Rig-Datei kann `room` den Raum beschreiben, in Metern (x nach rechts, y nach oben, z von der Bühnenwand in den Raum): `box` `[xmin, xmax, Höhe, hinten, vorne]`, `view` `[x, y, z, Abstand, Drehung, Neigung]` und `lines` als Linienzüge für Wände und Möbel. Lichterketten bekommen mit `path` ihren Verlauf als Liste von Punkten.

## Musikwünsche

Über das Notensymbol im Lichtpult lässt sich Musik suchen und mit einem Tipp wünschen. Wünsche stehen direkt nach dem laufenden Lied, neue kommen hinter die bisherigen und vor den Rest der Playlist, oder auf Wunsch als Nächstes. Umsortiert wird am Griff rechts. Sofort spielen oder die Warteschlange ersetzen geht nur über das Menü und mit Nachfrage. Die Lautstärke lässt sich dort direkt einstellen. „Neue Playlists holen“ startet den Abgleich in Music Assistant sofort, sonst läuft er dort nur einmal am Tag. Das geht nur mit einem Administrator-Konto.

Das Schloss oben rechts schaltet den Gästemodus ein: Dann gibt es nur noch die Musikseite, ohne Licht, Pause und Lautstärke. Zum Beenden das Schloss zwei Sekunden halten.

## Raumlicht

Über das Lampen-Symbol im Lichtpult leuchten Zimmerlampen aus Home Assistant in den Farben der Show mit, auch über Matter und Thread. Sie blenden bei einem neuen Look über, höchstens alle sechs Sekunden und eine Lampe nach der anderen, damit das Funknetz frei bleibt. Endet die Show, bekommen sie ihren alten Zustand zurück.

## Fernseher

Zeigt Cover, Songtext und eine Visualisierung in den Farben der Lampen. Läuft auch im Browser älterer LG-Fernseher (webOS 3). Eingestellt wird alles im Lichtpult über das Fernseher-Symbol.

- **Vom iPad starten:** Den Fernseher in Home Assistant als „LG webOS TV“ einrichten, dann im Lichtpult „Auf dem Fernseher starten“.
- **Von Hand:** Am Fernseher `http://<IP von Home Assistant>:8123/leskatv` öffnen und den angezeigten Code im Lichtpult bestätigen.
- **Uhr:** Klein unten rechts oder groß als eigene Anzeige, jeweils mit Datum. Zu einem Zeitpunkt nach Wahl (Datum und Uhrzeit oder jeden Tag) wird sie 1 bis 10 Minuten vorher riesig, mit Sekunden. Ab dem Zeitpunkt steht ein eigener Text darüber, die Dauer ist einstellbar (1 bis 30 Minuten). „Auf dem Fernseher testen“ spielt die Sekunden um den Zeitpunkt vor. Die Zeit kommt von Home Assistant.
- **Spontan:** Läuft die Anzeige, hat das Lichtpult die Knöpfe „Schriftzug zeigen“ und „Uhr zeigen“. Noch ein Tipp blendet wieder aus.

## Update installieren

Die Firmware steckt im Paket der Home-Assistant-Integration. Nach dem Update der Integration zeigt Home Assistant „Firmware“ als Update an, und die LED blinkt immer zweimal kurz. Dann entweder in Home Assistant auf **Installieren** tippen oder **Pin 14 kurz mit GND verbinden**. Home Assistant überträgt die Firmware im Heimnetz, das Gerät braucht dafür kein Internet. Während der Übertragung bleibt das Licht stehen.

„Jetzt nach Updates suchen“ beim LeskaLight fragt den Best Store sofort nach einem neuen Paket und zeigt das Ergebnis als Benachrichtigung.

Beim ersten Mal koppeln sich beide mit einem Schlüssel. Danach nimmt das Gerät Firmware nur noch von diesem Home Assistant an. Für einen neuen Schlüssel Pin 14 kurz mit GND verbinden und innerhalb einer Minute noch einmal installieren.

Meldet sich kein Home Assistant, sieht das Gerät stattdessen bei GitHub nach. Das geht nur, solange dieses Repository öffentlich ist.

Die neue Version läuft zuerst auf Probe. Erreicht sie nicht innerhalb von fünf Minuten das WLAN und Home Assistant oder GitHub, oder geht vorher der Strom weg, startet wieder die alte.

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
| `fahrplan.h` | Schläge und Musikteile von Music Assistant |
| `show.h`, `standard_show.h` | Show-Format und Automatik |
| `dmx.h` | Mischstufe und DMX-Ausgabe |
| `ausgang.h` | UDP: Uhrenabgleich, Fahrplan, WLED-Streifen (DDP) |
| `api.h`, `netz.h`, `seite.h` | Speichern, WLAN, Weboberfläche |
| `custom_components/leskalight/` | Integration für Home Assistant, Tests in `tests/` (`pytest`) |
| `ArduinoJson.h` | fremde Bibliothek, MIT-Lizenz |

Die Rechenteile laufen auch am PC: `g++ -o t test/show_test.cpp && ./t`. Befehle gibt es im seriellen Monitor (115200 Baud) mit `?`.
