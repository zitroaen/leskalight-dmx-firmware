"""Bindeglied zwischen Music Assistant, Home Assistant und dem Gerät."""

from __future__ import annotations

import asyncio
import json
import logging
import time
from datetime import timedelta
from pathlib import Path
from typing import Any

from aiohttp import ClientError
from homeassistant.components import persistent_notification
from homeassistant.config_entries import ConfigEntry
from homeassistant.core import HomeAssistant
from homeassistant.exceptions import HomeAssistantError
from homeassistant.helpers.aiohttp_client import async_get_clientsession
from homeassistant.helpers.device_registry import DeviceInfo
from homeassistant.helpers.storage import Store
from homeassistant.helpers.update_coordinator import DataUpdateCoordinator, UpdateFailed
from yarl import URL

from .const import BASS_BINS, CONF_IDENTITY, DOMAIN, SENDSPIN_PORT, UDP_PORT
from .geraet import Geraet, GeraetFehler
from .musik import STILLE, Bild, Fahrplan, einwuerfe, lichtfarben, textzeilen
from .raumlicht import Raumlicht
from .sendezeit import Sendezeit, jetzt_us, verbinde
from .sendspin import Verbindung
from .songtext import suche as suche_songtext
from .spieler import Spieler
from .tv import Fernseher
from .wuensche import Wuensche

_LOGGER = logging.getLogger(__name__)
AUTO, AUS = "auto", "aus"

FIRMWARE = Path(__file__).parent / "firmware"
NEUSTART = 5  # Sekunden, bis sich das Gerät frühestens wieder meldet


def _lies_firmware() -> dict[str, Any] | None:
    """Beschreibung der mitgelieferten Firmware. Im Quellcode fehlt sie, nur fertige Pakete haben eine."""
    try:
        d = json.loads((FIRMWARE / "lolin32.json").read_text(encoding="utf-8"))
        return {"version": str(d["version"]), "build": int(d["build"])}
    except (OSError, ValueError, KeyError, TypeError):
        return None


type LeskaEintrag = ConfigEntry[Zentrale]


class Zentrale(DataUpdateCoordinator[dict[str, Any]]):
    """Fragt das Gerät ab, folgt der Musik und schickt den Fahrplan."""

    config_entry: LeskaEintrag

    def __init__(self, hass: HomeAssistant, eintrag: LeskaEintrag, host: str) -> None:
        super().__init__(hass, _LOGGER, config_entry=eintrag, name="LeskaLight", update_interval=timedelta(seconds=2))
        self.geraet = Geraet(async_get_clientsession(hass), host)
        self.show: dict[str, Any] = {}
        self.rig: dict[str, Any] = {}
        self.status: dict[str, Any] = {}
        self.plan = Fahrplan(BASS_BINS)
        self.zeit: Sendezeit | None = None
        self.verbindung: Verbindung | None = None
        self._strom = self._mit_takt = False
        self._aufgaben: list[asyncio.Task[None]] = []
        self._speicher: Store[dict[str, Any]] = Store(hass, 1, f"{DOMAIN}.{eintrag.entry_id}")
        self.merk: dict[str, Any] = {"folgen": AUTO, "songtexte": True, "stile": {}}
        self.folgt: str | None = None  # Player in Music Assistant, zu dessen Musik die Show läuft
        self.gruppenfehler: str | None = None
        self._gruppiert_mit: str | None = None
        self._nicht_vor = 0.0
        self._pause = 15  # Sekunden bis zum nächsten Versuch, wächst mit jedem Fehlschlag
        self.titel: dict[str, Any] = {}
        self._titel_id: str | None = None
        self._farben: list[str] | None = None
        self._gemeldet: Any = None
        self._stellen: list[tuple[int, str, int]] = []
        self._erledigt: set[int] = set()
        self.liedtext: dict[str, Any] = {"key": int(time.time()), "lines": [], "plain": None}
        self._vor_titelstil: dict[str, Any] | None = None
        self._zaehler = self._aussetzer = 0
        self._pause_seit = 0
        self.musik = Spieler(self)
        self.tv = Fernseher(self)
        self.raum = Raumlicht(self)
        self.wuensche = Wuensche(self)
        self.strom_nr = 1  # zählt Sprünge, damit der Fernseher Altes verwirft
        self._live: tuple[float, dict[str, Any]] = (0.0, {})
        self._live_schloss = asyncio.Lock()
        self.firmware: dict[str, Any] | None = None  # im Paket mitgelieferte Firmware: version, build
        self.installiert = False  # Übertragung läuft

    # ---------- Start und Ende ----------
    async def starte(self) -> None:
        """Alles in Gang setzen."""
        self.merk |= await self._speicher.async_load() or {}
        self.wuensche.geladen()
        self.firmware = await self.hass.async_add_executor_job(_lies_firmware)
        await self.lade_stammdaten()
        self.zeit = await verbinde(self.status["ip"], UDP_PORT)
        eintrag = self.config_entry
        if server := self.sendspin_host():
            self.verbindung = Verbindung(
                async_get_clientsession(self.hass),
                f"ws://{server}:{SENDSPIN_PORT}/sendspin",
                "LeskaLight",
                eintrag.data[CONF_IDENTITY],
                Path(self.hass.config.path(".storage", f"{DOMAIN}.{eintrag.entry_id}.sendspin")),
                self,
            )
            self._aufgaben.append(eintrag.async_create_background_task(self.hass, self.verbindung.laufe(), "leskalight sendspin"))
        self._aufgaben.append(eintrag.async_create_background_task(self.hass, self._sende(), "leskalight fahrplan"))
        self._aufgaben.append(eintrag.async_create_background_task(self.hass, self._folge(), "leskalight folgen"))
        self._aufgaben.append(eintrag.async_create_background_task(self.hass, self.raum.laufe(), "leskalight raumlicht"))

    async def stoppe(self) -> None:
        """Verbindungen schließen."""
        for a in self._aufgaben:
            a.cancel()
        await asyncio.gather(*self._aufgaben, return_exceptions=True)
        if self.zeit:
            self.zeit.fahrplan(False)
            self.zeit.schliesse()

    def sendspin_host(self) -> str | None:
        """Adresse von Music Assistant, übernommen aus der eingerichteten Integration."""
        if host := self.config_entry.options.get("sendspin_host"):
            return host
        for e in self.hass.config_entries.async_entries("music_assistant"):
            if url := e.data.get("url"):
                return URL(url).host
        return None

    @property
    def mass(self) -> Any | None:
        """Client der Music-Assistant-Integration."""
        for e in self.hass.config_entries.async_loaded_entries("music_assistant"):
            return getattr(e.runtime_data, "mass", None)
        return None

    @property
    def device_info(self) -> DeviceInfo:
        """Eintrag im Geräteregister."""
        return DeviceInfo(
            identifiers={(DOMAIN, self.config_entry.unique_id or self.config_entry.entry_id)},
            name="LeskaLight",
            manufacturer="LeskaLight",
            model="LeskaLight DMX",
            sw_version=self.status.get("version"),
            configuration_url=f"http://{self.geraet.host}",
        )

    # ---------- Gerät ----------
    async def lade_stammdaten(self) -> None:
        """Show, Lampen und Gerätestatus lesen."""
        self.show = await self.geraet.lies("show")
        self.rig = await self.geraet.lies("rig")
        self.status = await self.geraet.lies("status")
        await self._biete_an()

    async def _async_update_data(self) -> dict[str, Any]:
        if self.installiert:  # das Gerät ist beschäftigt oder startet neu
            return self.data
        try:
            daten = await self.geraet.lies("live")
            self._zaehler += 1
            if self.show and (daten["set"]["show"] != self.show["name"] or self._zaehler % 30 == 0):
                rig, ip = self.rig, self.status["ip"]
                await self.lade_stammdaten()
                if [f["id"] for f in rig["fixtures"]] != [f["id"] for f in self.rig["fixtures"]] or ip != self.status["ip"]:
                    self.hass.config_entries.async_schedule_reload(self.config_entry.entry_id)
        except GeraetFehler as err:
            self._aussetzer += 1
            if self.data and self._aussetzer < 4:  # bei schwachem WLAN geht mal eine Antwort verloren
                return self.data
            raise UpdateFailed(str(err)) from err
        self._aussetzer = 0
        self._gemeldet_pruefen(daten)
        if daten.get("fwWish") and self.firmware_neu:  # am Gerät wurde Pin 14 ausgelöst
            self.config_entry.async_create_background_task(self.hass, self._installiere_auf_wunsch(), "leskalight firmware")
        return daten

    # ---------- Firmware ----------
    @property
    def firmware_neu(self) -> bool:
        """Die mitgelieferte Firmware ist neuer als die auf dem Gerät."""
        return bool(self.firmware) and self.firmware["build"] > self.status.get("build", 0)

    async def _biete_an(self) -> None:
        """Dem Gerät sagen, welche Version bereitliegt. Dann blinkt es und fragt nicht mehr bei GitHub."""
        if self.firmware and "build" in self.status:
            await self.geraet.biete_firmware_an(self.firmware["build"], self.firmware["version"])

    async def suche_update(self) -> None:
        """Jetzt nach einer neuen Version sehen und das Ergebnis als Benachrichtigung zeigen."""
        paket = None
        if self.hass.services.has_service("best_store", "refresh"):
            await self.hass.services.async_call("best_store", "refresh", blocking=True)
            paket = next((s for s in self.hass.states.async_all("update") if s.attributes.get("domain") == DOMAIN and "repository" in s.attributes), None)
        self.firmware = await self.hass.async_add_executor_job(_lies_firmware)
        try:
            self.status = await self.geraet.lies("status")
            await self._biete_an()
        except GeraetFehler as err:
            raise HomeAssistantError(str(err)) from err
        self.async_update_listeners()
        laeuft = self.status.get("version")
        if self.firmware_neu:
            text = f"Version {self.firmware['version']} liegt bereit, auf dem Gerät läuft {laeuft}. Installiere sie über „Firmware“ beim LeskaLight."
        elif paket is not None and paket.attributes.get("error"):
            text = f"Best Store konnte nicht nachsehen: {paket.attributes['error']}"
        elif paket is not None and paket.state == "on":
            text = f"Im Best Store gibt es {paket.attributes.get('latest_version')}. Installiere sie zuerst dort und drücke dann noch einmal auf „Jetzt nach Updates suchen“."
        elif paket is None:
            text = f"In Home Assistant liegt nichts Neueres als {laeuft}. Neue Pakete kommen über den Best Store, dort wurde LeskaLight nicht gefunden."
        else:
            text = f"Alles aktuell. Auf dem Gerät läuft {laeuft}."
        persistent_notification.async_create(self.hass, text, "LeskaLight: Firmware", f"{DOMAIN}_firmware")

    async def _installiere_auf_wunsch(self) -> None:
        try:
            await self.installiere_firmware()
        except HomeAssistantError as err:
            _LOGGER.error("Firmware-Update fehlgeschlagen: %s", err)

    async def installiere_firmware(self) -> None:
        """Mitgelieferte Firmware übertragen und warten, bis das Gerät damit läuft."""
        if self.installiert:
            raise HomeAssistantError("Das Update läuft schon")
        if self.firmware is None:
            raise HomeAssistantError("In diesem Paket steckt keine Firmware")
        self.installiert = True
        self.async_update_listeners()
        try:
            self.status = await self.geraet.lies("status")
            if "build" not in self.status:
                raise HomeAssistantError("Die Firmware auf dem Gerät kann das noch nicht. Aktualisiere sie einmal über Pin 14 oder USB")
            if not self.merk.get("schluessel") or not self.status["paired"]:
                await self.merke(schluessel=await self.geraet.kopple())
            datei = await self.hass.async_add_executor_job((FIRMWARE / "leskalight-lolin32.bin").read_bytes)
            try:
                await self.geraet.sende_firmware(datei, self.merk["schluessel"])
            except GeraetFehler as err:
                if "Schluessel" not in str(err):
                    raise
                await self.merke(schluessel=await self.geraet.kopple())
                await self.geraet.sende_firmware(datei, self.merk["schluessel"])
            await asyncio.sleep(NEUSTART)
            for _ in range(60):
                try:
                    status = await self.geraet.lies("status")
                except GeraetFehler:
                    await asyncio.sleep(2)
                    continue
                if status.get("build") == self.firmware["build"]:
                    self.status = status
                    await self._biete_an()
                    return
                raise HomeAssistantError(f"Das Gerät läuft wieder mit Version {status['version']}. Die neue ist nicht gestartet")
            raise HomeAssistantError("Das Gerät hat sich nach dem Update nicht zurückgemeldet")
        except GeraetFehler as err:
            raise HomeAssistantError(str(err)) from err
        finally:
            self.installiert = False
            self.async_update_listeners()
            await self.async_request_refresh()

    async def live_jetzt(self) -> dict[str, Any]:
        """Frischer Stand fürs Lichtpult. Mehrere Bildschirme teilen sich eine Abfrage."""
        async with self._live_schloss:
            jetzt = self.hass.loop.time()
            if jetzt - self._live[0] > 0.09:
                self._live = (jetzt, await self.geraet.lies("live"))
            # Der Schlag gilt für den Moment der Abfrage
            alter = self.hass.loop.time() - self._live[0]
            d = self._live[1]
            return d | {"beat": d["beat"] + alter * d["bpm"] / 60} if "beat" in d else d

    def frischester_stand(self) -> dict[str, Any]:
        """Letzter bekannter Stand, ohne das Gerät noch einmal zu fragen."""
        return self._live[1] if self.hass.loop.time() - self._live[0] < 2 else self.data or {}

    async def befehl(self, **daten: Any) -> None:
        """Anweisung ans Gerät, danach gleich den neuen Stand holen."""
        try:
            await self.geraet.live(**daten)
        except GeraetFehler as err:
            raise HomeAssistantError(str(err)) from err
        await self.async_request_refresh()

    async def merke(self, **neu: Any) -> None:
        """Eigene Einstellung dauerhaft speichern."""
        self.merk |= neu
        await self._speicher.async_save(self.merk)
        self.async_update_listeners()

    # ---------- Musikdaten von Sendspin ----------
    def zustand(self, zustand: str) -> None:
        """Verbindung zu Music Assistant hat sich geändert."""
        self._gruppiert_mit = None
        self.async_update_listeners()

    def strom_start(self, mit_takt: bool) -> None:
        """Musik läuft."""
        self._strom, self._mit_takt = True, mit_takt

    def strom_leeren(self) -> None:
        """Sprung im Titel oder neue Warteschlange."""
        self.plan.leere()
        self._vergiss_kommendes()

    def _vergiss_kommendes(self) -> None:
        jetzt, m = jetzt_us(), self.plan.mitschnitt
        while m and m[-1][0] > jetzt:
            m.pop()
        self.strom_nr += 1

    def strom_ende(self) -> None:
        """Pause oder Stopp."""
        self._strom, self._pause_seit = False, jetzt_us()
        self.plan.leere()
        self._vergiss_kommendes()

    def rahmen(self, rahmen: list[Any]) -> None:
        """Schläge, Lautheit und Spektrum, einige Zehntelsekunden voraus."""
        jetzt = jetzt_us()
        for r in rahmen:
            if (delta := self.verbindung.eigene_zeit(r.timestamp_us)) is None:
                continue
            if r.is_downbeat is not None:
                self._mit_takt = True
                self.plan.schlag(jetzt + delta, r.is_downbeat)
            elif r.loudness is not None:
                self.plan.lautheit(r.loudness)
            elif r.spectrum is not None:
                self.plan.spektrum(jetzt + delta, r.spectrum)

    def farben(self, farbe: Any) -> None:
        """Farben des Covers."""
        self._farben = (
            lichtfarben([getattr(farbe, n, None) for n in ("primary", "accent", "background_dark", "background_light")])
            if farbe is not None
            else None
        )

    def titeldaten(self, daten: Any) -> None:
        """Titel und Interpret, falls die Music-Assistant-Integration fehlt."""
        if daten is not None and self.mass is None:
            self._neuer_titel({"title": getattr(daten, "title", None), "artist": getattr(daten, "artist", None), "uri": None})

    # ---------- Senden ----------
    async def _sende(self) -> None:
        runde = 0
        while True:
            try:
                self._sende_einmal(runde)
            except Exception:  # noqa: BLE001 - die Show soll weiterlaufen
                _LOGGER.exception("Fahrplan konnte nicht gesendet werden")
            runde += 1
            await asyncio.sleep(0.2)

    def _sende_einmal(self, runde: int) -> None:
        z = self.zeit
        assert z is not None
        if runde < 10 or runde % 10 == 0:
            z.frage()
        if not z.bereit:
            return
        jetzt = jetzt_us()
        stellen = self._faellige_stellen(jetzt)
        if self._strom:
            schlaege, bilder = self.plan.ausschnitt(jetzt)
            z.fahrplan(True, self.plan.bpm, schlaege, bilder, stellen)
        elif runde % 5 == 0 and jetzt - self._pause_seit > 1_500_000:
            # Pause: ganz ruhiges Licht. Ohne Music Assistant oder mit getipptem Tempo läuft die Show weiter.
            ruhe = self.verbindung is not None and self.verbindung.zustand == "verbunden" and self.merk["folgen"] != AUS and not (self.data or {}).get("locked")
            z.fahrplan(ruhe, bilder=[Bild(jetzt, STILLE, 0, 0, 0)] if ruhe else ())
        if not self._strom:  # ohne Musikdaten geht die Szene über den normalen Weg
            for zeit, cue, schlaege_n in stellen:
                if zeit - jetzt < 250_000 and zeit not in self._erledigt:
                    self._erledigt.add(zeit)
                    self.hass.async_create_task(self._leise(scene=cue, beats=schlaege_n))

    async def _leise(self, **daten: Any) -> None:
        try:
            await self.geraet.live(**daten)
        except GeraetFehler as err:
            _LOGGER.debug("%s", err)

    def position(self) -> float | None:
        """Stelle im Titel in Millisekunden."""
        if self._strom and self.verbindung and (p := self.verbindung.position()) is not None:
            return p
        if (m := self.mass) and self.folgt and (s := m.players.get(self.folgt)) and s.playback_state == "playing":
            media = s.current_media
            for quelle, name, um in ((media, "elapsed_time", "elapsed_time_last_updated"), (s, "elapsed_time", "elapsed_time_last_updated")):
                e, u = getattr(quelle, name, None), getattr(quelle, um, None)
                if e is not None and u:
                    return (e + time.time() - u) * 1000
        return None

    def _faellige_stellen(self, jetzt: int) -> list[tuple[int, str, int]]:
        if not self._stellen or not self.merk["songtexte"] or (p := self.position()) is None:
            return []
        gleich = []
        for ms, cue, n in self._stellen:
            if -300 < ms - p < 2500:
                gleich.append((self.plan.naechster_schlag(jetzt + int((ms - p) * 1000)), cue, n))
        return gleich[:2]

    # ---------- Der Musik folgen ----------
    def spieler(self) -> dict[str, str]:
        """Mögliche Player in Music Assistant: ID und Name."""
        if (m := self.mass) is None:
            return {}
        eigene = self.verbindung.client_id if self.verbindung else None
        return {
            p.player_id: p.name
            for p in m.players
            if p.available and p.enabled and p.player_id != eigene and p.type in ("player", "stereo_pair", "group")
        }

    @staticmethod
    def _aus_warteschlange(m: Any, p: Any) -> bool:
        """Music Assistant spielt hier selbst. Fernsehton oder andere Apps lassen sich nicht gruppieren."""
        quelle = getattr(p.current_media, "source_id", None)
        return bool(quelle) and m.player_queues.get(quelle) is not None

    async def _folge(self) -> None:
        while True:
            try:
                await self._folge_einmal()
            except Exception as err:  # noqa: BLE001 - beim nächsten Mal wieder
                _LOGGER.debug("Folgen: %s", err)
            await asyncio.sleep(1)

    async def _folge_einmal(self) -> None:
        if (m := self.mass) is None:
            self.folgt = None
            self._melde_titel()
            return
        wahl, da = self.merk["folgen"], self.spieler()
        if wahl == AUS:
            ziel = None
        elif wahl == AUTO:
            spielt = [
                p.player_id
                for p in m.players
                if p.player_id in da and p.playback_state == "playing" and not p.synced_to and not p.active_group and self._aus_warteschlange(m, p)
            ]
            ziel = self.folgt if self.folgt in spielt else (spielt[0] if spielt else self.folgt if self.folgt in da else None)
        else:
            ziel = wahl if wahl in da else None
        if ziel != self.folgt:
            self.folgt = ziel
            self._nicht_vor, self._pause, self.gruppenfehler = 0.0, 15, None
            self.async_update_listeners()
        await self._gruppiere(m, ziel)
        if ziel and (p := m.players.get(ziel)) and p.playback_state == "playing" and (media := p.current_media):
            pal = getattr(media, "palette", None)
            if pal is not None and (f := lichtfarben([getattr(pal, n, None) for n in ("primary", "accent", "background_dark")])):
                self._farben = f
            self._neuer_titel({"title": media.title, "artist": media.artist, "uri": media.uri, "player": ziel, "queue": media.source_id})
        self._melde_titel()

    async def _gruppiere(self, m: Any, ziel: str | None) -> None:
        """LeskaLight in Music Assistant zur Gruppe des spielenden Players stecken."""
        v = self.verbindung
        if v is None or v.zustand != "verbunden" or (ich := m.players.get(v.client_id)) is None:
            return
        if ziel is None:
            if self._gruppiert_mit and self.merk["folgen"] == AUS:
                await m.players.ungroup(v.client_id)
                self._gruppiert_mit = None
            return
        zp = m.players.get(ziel)
        drin = ich.synced_to == ziel or ich.active_group == ziel or (zp and v.client_id in zp.group_members)
        if drin:
            self._gruppiert_mit, self.gruppenfehler, self._pause = ziel, None, 15
            return
        jetzt = self.hass.loop.time()
        if jetzt < self._nicht_vor:
            return
        self._nicht_vor = jetzt + self._pause
        self._pause = min(300, self._pause * 2)
        try:
            await m.players.group(v.client_id, ziel)
            self._gruppiert_mit = ziel
        except Exception as err:  # noqa: BLE001 - Meldung von Music Assistant anzeigen
            fehler = str(err) or type(err).__name__
            if fehler != self.gruppenfehler:
                _LOGGER.warning("Music Assistant kann LeskaLight nicht mit %s verbinden: %s", zp.name if zp else ziel, fehler)
            self.gruppenfehler = fehler
        self.async_update_listeners()

    # ---------- Titel ----------
    def _neuer_titel(self, t: dict[str, Any]) -> None:
        kennung = f"{t.get('artist')}|{t.get('title')}"
        if kennung == self._titel_id or not t.get("title"):
            return
        self._titel_id, self.titel, self._stellen, self._erledigt = kennung, t, [], set()
        self.liedtext = {"key": self.liedtext["key"] + 1, "lines": [], "plain": None}
        self._stelle_titelstil(kennung)
        self.config_entry.async_create_background_task(self.hass, self._hole_text(kennung, t), "leskalight songtext")
        self.async_update_listeners()

    def _melde_titel(self) -> None:
        """Titel und Farben ans Gerät, sobald sich etwas geändert hat."""
        stand = (self._titel_id, tuple(self._farben or ()))
        if self._titel_id is None or stand == self._gemeldet:
            return
        self._gemeldet = stand
        self.hass.async_create_task(
            self._leise(track={"title": self.titel["title"], "artist": self.titel.get("artist") or "", "colors": self._farben or []})
        )

    def _gemeldet_pruefen(self, daten: dict[str, Any]) -> None:
        """Nach einem Neustart des Geräts den Titel noch einmal schicken."""
        if self._titel_id and not daten.get("title"):
            self._gemeldet = None

    async def _hole_text(self, kennung: str, t: dict[str, Any]) -> None:
        if not self.merk["songtexte"] or (m := self.mass) is None or not self.show.get("words"):
            return
        try:
            stueck = None
            if q := m.player_queues.get(t.get("queue") or t.get("player") or ""):
                stueck = getattr(q.current_item, "media_item", None)
            if stueck is None and t.get("uri"):
                stueck = await m.music.get_item_by_uri(t["uri"])
            if stueck is None:
                return
        except Exception as err:  # noqa: BLE001 - ohne Text geht es auch
            _LOGGER.debug("Kein Songtext: %s", err)
            return
        glatt = lrc = None
        try:
            glatt, lrc = await m.metadata.get_track_lyrics(stueck)
        except Exception as err:  # noqa: BLE001
            _LOGGER.debug("Music Assistant liefert keinen Songtext: %s", err)
        if not lrc and kennung == self._titel_id and (dauer := getattr(stueck, "duration", None)):
            wer = next((a.name for a in getattr(stueck, "artists", None) or []), None) or t.get("artist") or ""
            for versuch in range(3):
                try:
                    lrc = await suche_songtext(async_get_clientsession(self.hass), t["title"], wer, dauer)
                    break
                except (ClientError, TimeoutError, ValueError) as err:
                    _LOGGER.debug("Songtextsuche, Versuch %s: %s", versuch + 1, err)
                    await asyncio.sleep(4)
        if kennung != self._titel_id:
            return
        self.liedtext = {"key": self.liedtext["key"] + 1, "lines": textzeilen(lrc or ""), "plain": glatt}
        if lrc:
            self._stellen = einwuerfe(lrc, self.show["words"])
            self.async_update_listeners()

    @property
    def textstellen(self) -> int:
        """So viele Szenen sind im laufenden Titel geplant."""
        return len(self._stellen)

    # ---------- Stil je Titel ----------
    # "level" gibt es nur bei fester Energie. Danach richtet sich auch die Reihenfolge: erst "energy", dann "level"
    FELDER, EINSTELLEN = ("energy", "level", "palette", "change", "show"), ("energy", "level", "palette", "change")

    def _stelle_titelstil(self, kennung: str) -> None:
        stil = self.merk["stile"].get(kennung)
        jetzt = {k: self.data["set"][k] for k in self.FELDER if k in self.data["set"]} if self.data else None
        if stil:
            if self._vor_titelstil is None:
                self._vor_titelstil = jetzt
            befehle: dict[str, Any] = {"set": {k: v for k, v in stil.items() if k in self.EINSTELLEN}}
            if jetzt and stil.get("show") not in (None, jetzt["show"]):
                befehle["show"] = stil["show"]
            if stil.get("cue"):
                befehle["cue"] = stil["cue"]
            self.hass.async_create_task(self._leise(**befehle))
        elif (alt := self._vor_titelstil) is not None:
            self._vor_titelstil = None
            befehle = {"set": {k: alt[k] for k in self.EINSTELLEN if k in alt}}
            if jetzt and alt["show"] != jetzt["show"]:
                befehle["show"] = alt["show"]
            self.hass.async_create_task(self._leise(**befehle))

    @property
    def hat_titelstil(self) -> bool:
        """Für den laufenden Titel ist ein Stil gemerkt."""
        return self._titel_id in self.merk["stile"]

    async def merke_titelstil(self) -> None:
        """Aktuelle Einstellungen für den laufenden Titel merken."""
        if not self._titel_id:
            raise HomeAssistantError("Es läuft gerade kein bekannter Titel")
        stil = {k: self.data["set"][k] for k in self.FELDER if k in self.data["set"]}
        if stil["change"] == 0:
            stil["cue"] = self.data["cue"]
        await self.merke(stile=self.merk["stile"] | {self._titel_id: stil})

    async def vergiss_titelstil(self) -> None:
        """Gemerkten Stil des laufenden Titels löschen."""
        await self.merke(stile={k: v for k, v in self.merk["stile"].items() if k != self._titel_id})

    # ---------- Show von einer KI ----------
    async def erstelle_show(self, name: str, beschreibung: str, ki: str | None) -> None:
        """Eine KI in Home Assistant entwirft Cues und Farben, das Gerät prüft sie."""
        from .ki import ANLEITUNG, lies_antwort, verbinde_mit_basis  # noqa: PLC0415

        basis = await self.geraet.lies("show/file?name=Party")
        rollen = sorted({t["role"] for t in self.rig["types"] if any(f["type"] == t["id"] for f in self.rig["fixtures"])})
        auftrag = ANLEITUNG.format(beschreibung=beschreibung, rollen=", ".join(rollen))
        fehler = ""
        for _ in range(3):
            daten = {"task_name": "LeskaLight Show", "instructions": auftrag + fehler}
            if ki:
                daten["entity_id"] = ki
            antwort = await self.hass.services.async_call("ai_task", "generate_data", daten, blocking=True, return_response=True)
            try:
                show = verbinde_mit_basis(basis, lies_antwort(antwort["data"]), name)
                await self.geraet.speichere_show(show)
            except (GeraetFehler, ValueError, KeyError, TypeError) as err:
                fehler = f"\n\nDein letzter Versuch wurde abgelehnt: {err}. Bitte korrigiere das und antworte wieder nur mit JSON."
                continue
            await self.lade_stammdaten()
            await self.async_request_refresh()
            return
        raise HomeAssistantError(f"Die KI hat keine gültige Show geliefert.{fehler}")

