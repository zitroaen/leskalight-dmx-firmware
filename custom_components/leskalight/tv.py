"""Anzeige für den Fernseher: Cover, Songtext und Visualisierung. Läuft auch im alten Browser von LG webOS 3.

Der Fernseher meldet sich nicht mit Passwort an. Er zeigt einen Code, der im Lichtpult bestätigt wird, und bekommt danach nur diese Anzeige.
"""

from __future__ import annotations

import asyncio
import contextlib
import hashlib
import logging
import secrets
import socket
import time
from bisect import bisect_right
from datetime import timedelta
from ipaddress import ip_address
from pathlib import Path
from typing import Any

import voluptuous as vol
from aiohttp import web
from homeassistant.components.http import KEY_HASS, HomeAssistantView
from homeassistant.core import HomeAssistant
from homeassistant.exceptions import HomeAssistantError
from homeassistant.helpers import entity_registry as er
from homeassistant.util import dt as dt_util
from homeassistant.util.network import is_local

from .geraet import GeraetFehler
from .sendezeit import jetzt_us

_LOGGER = logging.getLogger(__name__)
SEITE = Path(__file__).parent / "frontend" / "tv.html"
INHALT = ("auto", "cover", "karaoke", "visual", "uhr")
VISUAL = ("wechsel", "spektrum", "wellen", "kreis", "nebel", "aus")
EINSTELLUNG = vol.Schema(
    {
        vol.Optional("inhalt"): vol.In(INHALT),
        vol.Optional("visual"): vol.In(VISUAL),
        vol.Optional("staerke"): vol.All(vol.Coerce(int), vol.Range(10, 100)),
        vol.Optional("bewegung"): vol.In(("ruhig", "normal", "wild")),
        vol.Optional("farben"): vol.In(("lampen", "cover", "bunt")),
        vol.Optional("schrift"): vol.In(("klein", "normal", "gross")),
        vol.Optional("uhr"): bool,  # klein unten rechts
        vol.Optional("mitternacht"): vol.All(vol.Coerce(int), vol.In((0, 1, 2, 5, 10))),  # so viele Minuten vor dem Zeitpunkt wird sie riesig
        vol.Optional("moment_datum"): vol.Any("", vol.All(str, vol.Datetime("%Y-%m-%d"))),  # leer: jeden Tag
        vol.Optional("moment_zeit"): vol.All(str, vol.Datetime("%H:%M")),
        vol.Optional("moment_nachher"): vol.All(vol.Coerce(int), vol.In((1, 3, 5, 10, 15, 30))),  # Minuten
        vol.Optional("moment_text"): vol.All(str, vol.Length(max=60)),
        # Schriftzug, wenn der Songtext zu Ende ist und die Musik noch läuft
        vol.Optional("schluss"): bool,
        vol.Optional("schluss_klein"): vol.All(str, vol.Length(max=60)),
        vol.Optional("schluss_gross"): vol.All(str, vol.Length(max=60)),
        vol.Optional("schluss_dauer"): vol.All(vol.Coerce(int), vol.Range(3, 30)),
    }
)
VORGABE = {"inhalt": "auto", "visual": "wechsel", "staerke": 75, "bewegung": "normal", "farben": "lampen", "schrift": "normal", "uhr": False, "mitternacht": 5, "moment_zeit": "00:00", "moment_nachher": 3, "moment_text": "Ein frohes neues Jahr", "schluss": True, "schluss_klein": "Proudly supported by", "schluss_gross": "LeskaLight.", "schluss_dauer": 5}
WARTEZEIT, VORAUS = 600, 3_000_000
BROWSER, AUS = "com.webos.app.browser", ("off", "unavailable", "unknown")


def _wecke(mac: str) -> None:
    """Wake-on-LAN ins eigene Netz."""
    paket = b"\xff" * 6 + bytes.fromhex(mac.replace(":", "").replace("-", "")) * 16
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        s.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
        for _ in range(3):
            s.sendto(paket, ("255.255.255.255", 9))


def _mac_aus_arp(ip: str) -> str | None:
    with contextlib.suppress(OSError):
        for zeile in Path("/proc/net/arp").read_text().splitlines()[1:]:
            teile = zeile.split()
            if len(teile) > 3 and teile[0] == ip and teile[3] != "00:00:00:00:00:00":
                return teile[3]
    return None


class Fernseher:
    """Einstellungen und gekoppelte Fernseher."""

    def __init__(self, zentrale: Any) -> None:
        self._z = zentrale
        self._wartet: dict[str, tuple[str, float]] = {}  # Kennung -> Code, zuletzt gesehen
        self._da: dict[str, float] = {}
        self._startet = self._voll = False
        self.probe = 0  # zählt, wie oft der Schriftzug zur Probe gezeigt werden soll
        self.probe_uhr = 0  # dasselbe für Mitternacht
        self._zeig: tuple[str, float] = ("", 0.0)  # spontan eingeblendet: was und bis wann
        self._fehler = ""

    @property
    def einstellung(self) -> dict[str, Any]:
        """Was der Fernseher zeigt."""
        silvester = dt_util.now() - timedelta(days=1)  # am Neujahrstag selbst gilt noch dieser
        return VORGABE | {"moment_datum": f"{silvester.year + 1}-01-01"} | self._z.merk.get("tv", {})

    @property
    def zeig(self) -> str:
        """Was gerade spontan eingeblendet ist: text, uhr oder nichts."""
        return self._zeig[0] if time.monotonic() < self._zeig[1] else ""

    def kurz(self) -> dict[str, Any]:
        """Für die Knöpfe im Lichtpult."""
        jetzt = time.monotonic()
        return {"online": any(jetzt - um < 6 for um in self._da.values()), "zeig": self.zeig}

    def zeige(self, was: str) -> None:
        """Schriftzug oder riesige Uhr kurz einblenden. Noch einmal derselbe Knopf blendet wieder aus."""
        e = self.einstellung
        if was == "text" and not (e["schluss_klein"] or e["schluss_gross"]):
            raise HomeAssistantError("Trag zuerst einen Schriftzug ein (Fernseher-Symbol)")
        dauer = 12.0 if was == "uhr" else e["schluss_dauer"] + 1.5
        self._zeig = ("", 0.0) if self.zeig == was else (was, time.monotonic() + dauer)

    def _raeume_auf(self) -> None:
        jetzt = time.monotonic()
        self._wartet = {k: v for k, v in self._wartet.items() if jetzt - v[1] < WARTEZEIT}

    def stand(self, hass: HomeAssistant) -> dict[str, Any]:
        """Für das Lichtpult."""
        jetzt = time.monotonic()
        api = hass.config.api
        return {
            "set": self.einstellung,
            "waiting": [c for c, um in self._wartet.values() if jetzt - um < 6],
            "paired": len(self._z.merk.get("tv_zugang", [])),
            "online": sum(jetzt - um < 6 for um in self._da.values()),
            "control": self._geraet(hass) is not None,
            "starting": self._startet,
            "error": self._fehler,
            "url": f"{'https' if api.use_ssl else 'http'}://{api.local_ip}:{api.port}/leskatv" if api else "/leskatv",
        }

    # ---------- Starten über die LG-Integration ----------
    @staticmethod
    def _geraet(hass: HomeAssistant) -> er.RegistryEntry | None:
        """Der LG-Fernseher aus Home Assistant."""
        return next((e for e in er.async_get(hass).entities.values() if e.platform == "webostv" and e.domain == "media_player" and not e.disabled), None)

    def starte(self, hass: HomeAssistant) -> None:
        """Anzeige auf dem Fernseher öffnen. Dauert beim Einschalten etwas, deshalb im Hintergrund."""
        if (geraet := self._geraet(hass)) is None:
            raise HomeAssistantError("Der Fernseher ist noch nicht in Home Assistant eingerichtet")
        if self._startet:
            return
        self._startet, self._fehler = True, ""
        self._z.config_entry.async_create_background_task(hass, self._starte(hass, geraet), "leskalight fernseher")

    async def _starte(self, hass: HomeAssistant, geraet: er.RegistryEntry) -> None:
        try:
            schluessel = self._z.merk.get("tv_start") or secrets.token_hex(16)
            kennung = hashlib.sha256(schluessel.encode()).hexdigest()
            zugang = [k for k in self._z.merk.get("tv_zugang", []) if k != kennung]
            await self._z.merke(tv_start=schluessel, tv_zugang=[*zugang, kennung][-8:])
            if not await self._ist_an(hass, geraet):
                self._fehler = "Der Fernseher geht nicht an. Schalte ihn ein und tippe noch einmal auf Starten."
                return
            self._da.pop(kennung, None)
            await self._befehl(hass, geraet, "system.launcher/open", {"target": f"{self.stand(hass)['url']}#{schluessel}"})
            for _ in range(40):
                await asyncio.sleep(0.5)
                if kennung in self._da:
                    break
            else:
                self._fehler = "Der Browser am Fernseher hat die Seite nicht geöffnet."
                return
            await asyncio.sleep(2)
            if not self._voll:  # Vollbild erlaubt der Browser nur nach einem Tastendruck
                with contextlib.suppress(Exception):
                    await hass.services.async_call("webostv", "button", {"entity_id": geraet.entity_id, "button": "ENTER"}, blocking=True)
        except Exception as err:  # noqa: BLE001 - Meldung im Lichtpult zeigen
            _LOGGER.debug("Fernseher: %s", err)
            self._fehler = f"Der Fernseher hat nicht reagiert: {err}"
        finally:
            self._startet = False

    async def _ist_an(self, hass: HomeAssistant, geraet: er.RegistryEntry) -> bool:
        def an() -> bool:
            return (s := hass.states.get(geraet.entity_id)) is not None and s.state not in AUS

        eintrag = hass.config_entries.async_get_entry(geraet.config_entry_id or "")
        ip = eintrag.data.get("host", "") if eintrag else ""
        mac = next((s.attributes.get("mac") for s in hass.states.async_all("device_tracker") if ip and s.attributes.get("ip") == ip and s.attributes.get("mac")), None)
        mac = mac or await hass.async_add_executor_job(_mac_aus_arp, ip) or self._z.merk.get("tv_mac")
        if mac and mac != self._z.merk.get("tv_mac"):
            await self._z.merke(tv_mac=mac)
        for i in range(90):
            if an():
                return True
            if not mac:
                return False
            if i % 10 == 0:
                await hass.async_add_executor_job(_wecke, mac)
            await asyncio.sleep(0.5)
        return False

    @staticmethod
    async def _befehl(hass: HomeAssistant, geraet: er.RegistryEntry, befehl: str, daten: dict[str, Any]) -> None:
        await hass.services.async_call("webostv", "command", {"entity_id": geraet.entity_id, "command": befehl, "payload": daten}, blocking=True)

    async def beende(self, hass: HomeAssistant) -> None:
        """Browser am Fernseher schließen."""
        if (geraet := self._geraet(hass)) is None:
            raise HomeAssistantError("Der Fernseher ist noch nicht in Home Assistant eingerichtet")
        self._da.clear()
        await self._befehl(hass, geraet, "system.launcher/close", {"id": BROWSER})

    async def stelle(self, neu: dict[str, Any]) -> None:
        """Anzeige ändern."""
        await self._z.merke(tv=self.einstellung | neu)

    async def erlaube(self, code: str) -> bool:
        """Den Fernseher mit diesem Code koppeln."""
        for kennung, (c, _) in self._wartet.items():
            if c == code:
                del self._wartet[kennung]
                await self._z.merke(tv_zugang=[*self._z.merk.get("tv_zugang", []), kennung][-8:])
                return True
        return False

    async def vergiss(self) -> None:
        """Alle Fernseher abmelden."""
        self._da.clear()
        await self._z.merke(tv_zugang=[], tv_start=None)

    def pruefe(self, schluessel: str, voll: bool = False) -> str | None:
        """None, wenn der Fernseher gekoppelt ist, sonst der Code für die Kopplung."""
        kennung = hashlib.sha256(schluessel.encode()).hexdigest()
        jetzt = time.monotonic()
        if kennung in self._z.merk.get("tv_zugang", []):
            self._da[kennung], self._voll = jetzt, voll
            return None
        self._raeume_auf()
        if kennung in self._wartet:
            code = self._wartet[kennung][0]
        elif len(self._wartet) >= 5:
            return ""
        else:
            vergeben = {c for c, _ in self._wartet.values()}
            while (code := f"{secrets.randbelow(9000) + 1000}") in vergeben:
                pass
        self._wartet[kennung] = (code, jetzt)
        return code

    async def daten(self, seit: int, strom: int, text: int) -> dict[str, Any]:
        """Alles für die nächsten Bilder. Zeiten in Millisekunden der eigenen Uhr."""
        z = self._z
        d: dict[str, Any] = {"set": self.einstellung, "music": z.musik.stand(), "stream": z.strom_nr, "probe": self.probe, "probe_uhr": self.probe_uhr, "zeig": self.zeig}
        try:
            live = await z.live_jetzt()
            d |= {k: live[k] for k in ("beat", "bpm", "blackout", "part", "energy", "cover") if k in live}
            # Farben der Lampen, die gerade leuchten, von links nach rechts
            d["colors"] = [[round(255 * min(1, max(0, v))) for v in o[2:5]] for o in live.get("out", []) if o[1] > 0.05 and max(o[2:5]) > 0.1][:8]
        except GeraetFehler:
            d["colors"] = []
        if text != z.liedtext["key"]:
            d["lyrics"] = z.liedtext
        jetzt = jetzt_us()
        ab = max(jetzt - 200_000, seit * 1000 + 999 if strom == z.strom_nr else 0)
        bilder = list(z.plan.mitschnitt)
        i = bisect_right(bilder, ab, key=lambda b: b[0])
        voll = 65535
        d["spectrum"] = [[t // 1000, "".join(f"{min(255, max(0, w) * 255 // voll):02x}" for w in werte)] for t, werte in bilder[i:] if t < jetzt + VORAUS]
        d["now"] = jetzt_us() // 1000
        # Ortszeit von Home Assistant, denn die Uhr eines Fernsehers ohne Internet geht oft falsch
        ort = dt_util.now()
        d["wall"] = round((ort.timestamp() + ort.utcoffset().total_seconds()) * 1000) - d["now"]
        return d


class Seite(HomeAssistantView):
    """Die Seite selbst, ohne Daten."""

    url = "/leskatv"
    name = "leskalight:tv"
    requires_auth = False

    def __init__(self, stand: str) -> None:
        self._stand = stand

    async def get(self, request: web.Request) -> web.Response:
        """Seite ausliefern."""
        text = await request.app[KEY_HASS].async_add_executor_job(SEITE.read_text, "utf-8")
        return web.Response(text=text.replace("@STAND@", self._stand), content_type="text/html", headers={"Cache-Control": "no-store"})


class Daten(HomeAssistantView):
    """Daten für gekoppelte Fernseher, nur aus dem eigenen Netz."""

    url = "/leskatv/daten"
    name = "leskalight:tv:daten"
    requires_auth = False

    def __init__(self, stand: str, zentrale: Any) -> None:
        self._stand, self._zentrale = stand, zentrale

    async def get(self, request: web.Request) -> web.Response:
        """Kopplungscode oder die Anzeige."""
        schluessel = request.headers.get("X-TV", "")
        try:
            eigen = is_local(ip_address(request.remote or ""))
        except ValueError:
            eigen = False
        if not eigen or not 16 <= len(schluessel) <= 64:
            return web.Response(status=403)
        if (z := self._zentrale(request.app[KEY_HASS])) is None:
            return web.Response(status=503)
        antwort: dict[str, Any] = {"version": self._stand}
        if (code := z.tv.pruefe(schluessel, request.query.get("voll") == "1")) is not None:
            antwort["code"] = code
        else:

            def zahl(name: str) -> int:
                wert = request.query.get(name, "0")
                return int(wert) if wert.isdecimal() and len(wert) < 16 else 0

            antwort |= await z.tv.daten(zahl("seit"), zahl("strom"), zahl("text"))
        return self.json(antwort, headers={"Cache-Control": "no-store"})
