"""Musik für das Lichtpult: was läuft, was kommt, weiter, Lautstärke. Läuft über Music Assistant."""

from __future__ import annotations

import asyncio
import contextlib
from typing import Any

from homeassistant.exceptions import HomeAssistantError


class Spieler:
    """Bedient den Player, zu dessen Musik die Show läuft."""

    def __init__(self, zentrale: Any) -> None:
        self._z = zentrale
        self._zuletzt: str | None = None

    def _player(self) -> Any | None:
        if (m := self._z.mass) is None:
            return None
        if self._z.folgt:
            if self._z.folgt != self._z.merk.get("player"):  # auch nach einem Neustart ohne Musik noch bekannt
                self._z.hass.async_create_task(self._z.merke(player=self._z.folgt))
            self._zuletzt = self._z.folgt
        self._zuletzt = self._zuletzt or self._z.merk.get("player")
        return m.players.get(self._zuletzt) if self._zuletzt else None

    def _schlange(self, p: Any) -> Any | None:
        quelle = getattr(p.current_media, "source_id", None) or getattr(p, "active_source", None) or p.player_id
        return self._z.mass.player_queues.get(quelle) or self._z.mass.player_queues.get(p.player_id)

    def _danach(self, s: Any) -> str | None:
        """Nach einer Änderung an der Warteschlange meldet Music Assistant den nächsten Titel erst verspätet neu."""
        d = self._z.wuensche.danach
        return d[1] if d and d[0] == getattr(getattr(s, "current_item", None), "queue_item_id", None) else None

    def schlange(self) -> Any | None:
        """Warteschlange des Players, zu dem die Show läuft."""
        return self._schlange(p) if (p := self._player()) else None

    def _toene(self, p: Any) -> list[Any]:
        """Alle Player der Gruppe, die Ton ausgeben."""
        alle = [p, *(self._z.mass.players.get(i) for i in p.group_members if i != p.player_id)]
        return [x for x in alle if x is not None and getattr(x, "volume_level", None) is not None]

    def laut(self) -> int | None:
        """Mittlere Lautstärke der Gruppe."""
        toene = self._toene(p) if (p := self._player()) else []
        return round(sum(x.volume_level for x in toene) / len(toene)) if toene else None

    def _bild(self, was: Any) -> str | None:
        with contextlib.suppress(Exception):
            return self._z.mass.get_media_item_image_url(was, size=512)
        return None

    def stand(self) -> dict[str, Any] | None:
        """Für die Anzeige. None ohne Player."""
        if (p := self._player()) is None:
            return None
        s, media = self._schlange(p), p.current_media
        kommt = getattr(s, "next_item", None)
        return {
            "player": p.name,
            "state": str(getattr(p.playback_state, "value", p.playback_state)),
            "title": getattr(media, "title", None),
            "artist": getattr(media, "artist", None),
            "image": getattr(media, "image_url", None) or self._bild(getattr(s, "current_item", None)),
            "duration": getattr(media, "duration", None),
            "elapsed": pos / 1000 if (pos := self._z.position()) is not None else getattr(s, "corrected_elapsed_time", None),
            "lyrics": (t := self._z.liedtext)["key"],
            "karaoke": "sync" if t["lines"] else "plain" if t["plain"] else None,
            "next": self._danach(s) or getattr(kommt, "name", None),
            "crossfade": getattr(s, "crossfade_enabled", None),
            "volume": self.laut(),
        }

    async def tu(self, was: str, wert: Any = None) -> None:
        """Einen Befehl ausführen."""
        if (p := self._player()) is None or (s := self._schlange(p)) is None:
            raise HomeAssistantError("Gerade läuft nichts über Music Assistant")
        m = self._z.mass
        if was == "volume":
            await self._lautstaerke(m, p, int(wert))
        elif was == "crossfade":
            await m.player_queues.crossfade(s.queue_id, bool(wert))
        else:
            await getattr(m.player_queues, was)(s.queue_id)

    async def _lautstaerke(self, m: Any, p: Any, ziel: int) -> None:
        """Alle Player der Gruppe im gleichen Verhältnis verstellen."""
        toene = self._toene(p)
        if not toene:
            return
        jetzt = sum(x.volume_level for x in toene) / len(toene)
        await asyncio.gather(*(m.players.volume_set(x.player_id, min(100, round(x.volume_level * ziel / jetzt) if jetzt else ziel)) for x in toene))
