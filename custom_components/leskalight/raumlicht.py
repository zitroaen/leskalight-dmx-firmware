"""Zimmerlampen aus Home Assistant in den Farben der Show, zum Beispiel über Matter und Thread.

Diese Lampen hängen an langsamen Funknetzen. Deshalb gehen sie nicht im Takt mit, sondern blenden bei einem neuen Look weich über:
höchstens alle sechs Sekunden ein Wechsel, und jede Lampe bekommt ihren Befehl erst, wenn die vorige geantwortet hat.
"""

from __future__ import annotations

import asyncio
import logging
from typing import Any

import voluptuous as vol
from homeassistant.core import HomeAssistant
from homeassistant.exceptions import HomeAssistantError
from homeassistant.helpers import area_registry as ar
from homeassistant.helpers import config_validation as cv
from homeassistant.helpers import device_registry as dr
from homeassistant.helpers import entity_registry as er

_LOGGER = logging.getLogger(__name__)
ABSTAND, PAUSE = 6.0, 0.12  # Sekunden zwischen zwei Wechseln und zwischen zwei Lampen
EINSTELLUNG = vol.Schema(
    {
        vol.Optional("an"): bool,
        vol.Optional("lampen"): vol.All([cv.entity_domain("light")], vol.Length(max=20)),
        vol.Optional("helligkeit"): vol.All(vol.Coerce(int), vol.Range(5, 100)),
    }
)
FARBIG = {"hs", "xy", "rgb", "rgbw", "rgbww"}
TEIL = {"silence": 0.35, "calm": 0.55, "groove": 0.8, "build": 0.65, "drop": 1.0}


def _rgb(farbe: str) -> tuple[int, int, int]:
    return int(farbe[1:3], 16), int(farbe[3:5], 16), int(farbe[5:7], 16)


def _farbig(s: Any, plattform: str | None) -> bool:
    """Matter meldet auch bei reinen Weißlampen den Farbraum xy. Echte Farblampen können dort zusätzlich Farbton und Sättigung."""
    kann = set(s.attributes.get("supported_color_modes") or [])
    return bool(kann & ({"hs", "rgb"} if plattform == "matter" else FARBIG))


class Raumlicht:
    """Führt die gewählten Lampen mit."""

    def __init__(self, zentrale: Any) -> None:
        self._z = zentrale
        self._stand: Any = None
        self._runde = 0
        self._zuletzt = 0.0
        self._wecken = asyncio.Event()

    @property
    def einstellung(self) -> dict[str, Any]:
        """Gewählte Lampen und Helligkeit."""
        return {"an": False, "lampen": [], "helligkeit": 60} | self._z.merk.get("raum", {})

    async def stelle(self, neu: dict[str, Any]) -> None:
        """Einstellung ändern. Abgewählte Lampen bekommen ihren alten Zustand zurück."""
        weg = set(self.einstellung["lampen"]) - set(neu.get("lampen", self.einstellung["lampen"]))
        await self._z.merke(raum=self.einstellung | neu)
        if weg:
            await self._gib_zurueck(weg)
        self._stand, self._zuletzt = None, 0.0
        self._wecken.set()

    def auswahl(self) -> dict[str, Any]:
        """Für das Lichtpult: Einstellung und alle farbigen Lampen im Haus."""
        hass: HomeAssistant = self._z.hass
        ent, ger, raum = er.async_get(hass), dr.async_get(hass), ar.async_get(hass)
        lampen = []
        for s in hass.states.async_all("light"):
            e = ent.async_get(s.entity_id)
            if not FARBIG & set(s.attributes.get("supported_color_modes") or []) or (e and e.platform == "leskalight"):
                continue
            farbig = _farbig(s, e.platform if e else None)
            d = ger.async_get(e.device_id) if e and e.device_id else None
            a = raum.async_get_area((e and e.area_id) or (d and d.area_id) or "")
            gewaehlt = s.entity_id in self.einstellung["lampen"]
            if s.state != "unavailable" or gewaehlt:
                lampen.append({"id": s.entity_id, "name": s.name, "area": a.name if a else "", "ok": s.state != "unavailable", "color": farbig})
        return {"set": self.einstellung, "lights": sorted(lampen, key=lambda x: (x["area"], x["name"]))}

    # ---------- Ablauf ----------
    async def laufe(self) -> None:
        """Hintergrundaufgabe."""
        while True:
            try:
                await self._schritt()
            except Exception as err:  # noqa: BLE001 - eine Lampe darf die Show nie stören
                _LOGGER.debug("Raumlicht: %s", err)
            self._wecken.clear()
            try:
                async with asyncio.timeout(0.5):
                    await self._wecken.wait()
            except TimeoutError:
                pass

    async def _schritt(self) -> None:
        e, live = self.einstellung, self._z.frischester_stand()
        if not e["an"] or not e["lampen"] or not live or live.get("mode") != "auto":
            if self._z.merk.get("raum_vorher"):
                await self._gib_zurueck()
            self._stand = None
            return
        dunkel = bool(live.get("blackout"))
        stand = (dunkel, live.get("cue"), live.get("pal"), live.get("part"), tuple(live.get("cover") or ()) if live.get("album") else ())
        if stand == self._stand:
            return
        jetzt = self._z.hass.loop.time()
        eilig = self._stand is None or dunkel != self._stand[0]  # Blackout wartet nicht
        if not eilig and jetzt - self._zuletzt < ABSTAND:
            return
        if not dunkel and not (farben := self._farben(live)):
            return
        self._stand, self._zuletzt = stand, jetzt
        await self._merke_vorher(e["lampen"])
        if dunkel:
            await self._an_alle(e["lampen"], lambda i, s: ("turn_off", {}), 0.3)
            return
        self._runde += 1
        hell = max(1, round(e["helligkeit"] * TEIL.get(live.get("part"), 0.8) * (live.get("set") or {}).get("master", 1)))
        blende = 1.0 if live.get("part") == "drop" else 2.5

        def ziel(i: int, s: Any) -> tuple[str, dict[str, Any]]:
            e = er.async_get(self._z.hass).async_get(s.entity_id)
            if _farbig(s, e.platform if e else None):
                return "turn_on", {"brightness_pct": hell, "rgb_color": farben[(i + self._runde) % len(farben)]}
            weiss = {"color_temp_kelvin": max(2200, s.attributes.get("min_color_temp_kelvin") or 2200)} if "color_temp" in (s.attributes.get("supported_color_modes") or []) else {}
            return "turn_on", {"brightness_pct": max(1, hell // 3), **weiss}

        await self._an_alle(e["lampen"], ziel, blende)

    def _farben(self, live: dict[str, Any]) -> list[tuple[int, int, int]]:
        """Kräftige Farben der laufenden Palette, ohne Weiß und fast Schwarz."""
        if live.get("album") and live.get("cover"):
            roh = live["cover"]
        else:
            roh = next((p["colors"] for p in self._z.show.get("palettes", []) if p["name"] == live.get("pal")), [])
        alle = [_rgb(f) for f in roh]
        bunt = [f for f in alle if max(f) > 60 and max(f) - min(f) > 0.3 * max(f)]
        return bunt or alle

    async def _an_alle(self, lampen: list[str], ziel: Any, blende: float) -> None:
        for i, lampe in enumerate(lampen):
            s = self._z.hass.states.get(lampe)
            if s is None or s.state == "unavailable":
                continue
            dienst, daten = ziel(i, s)
            if s.attributes.get("supported_features", 0) & 32:
                daten = daten | {"transition": blende}
            await self._rufe(dienst, {"entity_id": lampe, **daten})
            await asyncio.sleep(PAUSE)

    async def _rufe(self, dienst: str, daten: dict[str, Any]) -> None:
        try:
            async with asyncio.timeout(4):
                await self._z.hass.services.async_call("light", dienst, daten, blocking=True)
        except (TimeoutError, HomeAssistantError) as err:
            _LOGGER.debug("%s: %s", daten["entity_id"], err)

    # ---------- Vorher und nachher ----------
    async def _merke_vorher(self, lampen: list[str]) -> None:
        vorher = dict(self._z.merk.get("raum_vorher") or {})
        neu = {}
        for lampe in lampen:
            if lampe in vorher or (s := self._z.hass.states.get(lampe)) is None or s.state == "unavailable":
                continue
            daten: dict[str, Any] = {}
            if s.state == "on":
                if (h := s.attributes.get("brightness")) is not None:
                    daten["brightness"] = h
                art = s.attributes.get("color_mode")
                if art == "color_temp" and (k := s.attributes.get("color_temp_kelvin")):
                    daten["color_temp_kelvin"] = k
                elif art in FARBIG and (hs := s.attributes.get("hs_color")):
                    daten["hs_color"] = list(hs)
            neu[lampe] = {"an": s.state == "on", "daten": daten}
        if neu:
            await self._z.merke(raum_vorher=vorher | neu)

    async def _gib_zurueck(self, nur: set[str] | None = None) -> None:
        vorher = dict(self._z.merk.get("raum_vorher") or {})
        teil = {k: v for k, v in vorher.items() if nur is None or k in nur}
        if not teil:
            return
        await self._z.merke(raum_vorher={k: v for k, v in vorher.items() if k not in teil})
        for lampe, v in teil.items():
            await self._rufe("turn_on" if v["an"] else "turn_off", {"entity_id": lampe, **(v["daten"] if v["an"] else {})})
            await asyncio.sleep(PAUSE)
