"""Verbindung zum LeskaLight-Gerät über HTTP."""

from __future__ import annotations

import asyncio
from typing import Any

import aiohttp


class GeraetFehler(Exception):
    """Das Gerät antwortet nicht oder lehnt etwas ab."""


class Geraet:
    """Die Schnittstelle des Geräts."""

    def __init__(self, session: aiohttp.ClientSession, host: str) -> None:
        self._session = session
        self.host = host

    async def _frage(self, methode: str, pfad: str, daten: Any = None) -> Any:
        try:
            async with asyncio.timeout(8):
                async with self._session.request(
                    methode, f"http://{self.host}/api/{pfad}", json=daten, headers={"X-LeskaLight": "1"}
                ) as antwort:
                    inhalt = await antwort.json(content_type=None)
        except (aiohttp.ClientError, TimeoutError, ValueError) as err:
            raise GeraetFehler(f"{self.host} antwortet nicht") from err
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

    async def loesche_show(self, name: str) -> None:
        """Eigene Show löschen."""
        await self._frage("POST", "show/delete", {"name": name})
