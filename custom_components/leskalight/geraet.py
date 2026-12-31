"""Verbindung zum LeskaLight-Gerät über HTTP."""

from __future__ import annotations

import asyncio
import hashlib
import hmac
import json
from typing import Any

import aiohttp


class GeraetFehler(Exception):
    """Das Gerät antwortet nicht oder lehnt etwas ab."""


class AlteFirmware(GeraetFehler):
    """Es ist ein LeskaLight, aber die Firmware kennt diese Schnittstelle noch nicht."""


class Geraet:
    """Die Schnittstelle des Geräts."""

    def __init__(self, session: aiohttp.ClientSession, host: str) -> None:
        self._session = session
        self.host = host

    async def _frage(self, methode: str, pfad: str, daten: Any = None) -> Any:
        try:
            async with asyncio.timeout(20 if pfad == "show" else 8):
                async with self._session.request(
                    methode, f"http://{self.host}/api/{pfad}", json=daten, headers={"X-LeskaLight": "1"}
                ) as antwort:
                    text = await antwort.text()
            inhalt = json.loads(text)
        except (aiohttp.ClientError, TimeoutError) as err:
            raise GeraetFehler(f"{self.host} antwortet nicht") from err
        except ValueError as err:
            if "LeskaLight" in text:
                raise AlteFirmware("Auf dem Gerät läuft noch eine alte Firmware") from err
            raise GeraetFehler(f"{self.host} ist kein LeskaLight") from err
        if antwort.status != 200:
            raise GeraetFehler(inhalt.get("error", f"Fehler {antwort.status}"))
        return inhalt

    async def lies(self, pfad: str) -> Any:
        """GET."""
        return await self._frage("GET", pfad)

    async def live(self, **daten: Any) -> None:
        """Eine Anweisung schicken."""
        await self._frage("POST", "live", daten)

    async def speichere_show(self, show: dict[str, Any]) -> None:
        """Show prüfen lassen, speichern und starten."""
        await self._frage("POST", "show", show)

    async def biete_firmware_an(self, build: int, version: str) -> None:
        """Dem Gerät sagen, welche Version in Home Assistant liegt."""
        await self._frage("POST", "update/offer", {"build": build, "version": version})

    async def kopple(self) -> str:
        """Schlüssel für Firmware-Updates holen."""
        return (await self._frage("POST", "pair", {}))["key"]

    async def sende_firmware(self, datei: bytes, schluessel: str) -> None:
        """Firmware übertragen. Das Gerät prüft Schlüssel und Prüfsumme und startet dann neu."""
        summe = hashlib.sha256(datei).hexdigest()
        kopf = {
            "X-LeskaLight": "1",
            "X-SHA256": summe,
            "X-Auth": hmac.new(schluessel.encode(), f"{summe}:{len(datei)}".encode(), "sha256").hexdigest(),
            "Content-Type": "application/octet-stream",
        }
        try:
            async with asyncio.timeout(240):
                async with self._session.post(f"http://{self.host}/api/firmware", data=datei, headers=kopf) as antwort:
                    inhalt = await antwort.json(content_type=None)
        except (aiohttp.ClientError, TimeoutError, ValueError) as err:
            raise GeraetFehler("Die Übertragung wurde unterbrochen") from err
        if antwort.status != 200:
            raise GeraetFehler(inhalt.get("error", f"Fehler {antwort.status}"))

    async def loesche_show(self, name: str) -> None:
        """Eigene Show löschen."""
        await self._frage("POST", "show/delete", {"name": name})
