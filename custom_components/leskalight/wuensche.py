"""Musikwünsche: suchen, hinten anstellen, umsortieren. Läuft über Music Assistant.

Eine Partyplaylist hat oft hunderte Titel. Ans echte Ende gestellt käme ein Wunsch nie dran. Deshalb stehen Wünsche als Block
direkt nach dem laufenden Lied, und „hinten“ heißt: hinter den letzten Wunsch, aber vor den Rest der Playlist.
Die Warteschlange wird nie nebenbei ersetzt, das geht nur über den eigenen Befehl „replace“.
"""

from __future__ import annotations

import asyncio
import contextlib
import logging
import re
from typing import Any

import voluptuous as vol
from homeassistant.exceptions import HomeAssistantError

_LOGGER = logging.getLogger(__name__)
SEITE, HOECHSTENS = 500, 5000  # Titel einer Playlist: so viele auf einmal holen, so viele insgesamt
VORAUS, ZURUECK, LUECKE = 150, 12, 3  # gezeigte Titel, gerade gelaufene, fremde Titel zwischen Wünschen
BEFEHL = {
    vol.Required("action"): vol.In(["add", "move", "remove", "play", "replace"]),
    vol.Optional("uri"): vol.All(str, vol.Length(max=300)),
    vol.Optional("item"): vol.All(str, vol.Length(max=100)),
    vol.Optional("items"): vol.All([str], vol.Length(min=1, max=HOECHSTENS)),
    vol.Optional("after"): vol.Any(None, vol.All(str, vol.Length(max=100))),
    vol.Optional("where", default="wishes"): vol.In(["next", "wishes"]),
}
# Nachgesungenes steht in Suchergebnissen oft weit oben, gemeint ist fast immer das Original
_NACHGEMACHT = re.compile(r"karaoke|originally performed|tribute|in the style of|instrumental|made famous|cover version|playback", re.IGNORECASE)


def _name(x: Any) -> str:
    return re.sub(r"[\W_]+", "", (x or "").lower())


class Wuensche:
    """Suche und Warteschlange für das Tablet."""

    def __init__(self, zentrale: Any) -> None:
        self._z = zentrale
        self._schloss = asyncio.Lock()
        self.danach: tuple[str, str] | None = None  # laufender Titel und Name des nächsten
        self._ids: list[str] = list(zentrale.merk.get("wuensche", []))

    def geladen(self) -> None:
        """Gemerkte Wünsche nach dem Start übernehmen."""
        self._ids = list(self._z.merk.get("wuensche", []))

    # ---------- Helfer ----------
    def _mass(self) -> Any:
        if (m := self._z.mass) is None:
            raise HomeAssistantError("Music Assistant ist gerade nicht erreichbar")
        return m

    def _schlange(self) -> Any:
        if (s := self._z.musik.schlange()) is None:
            raise HomeAssistantError("Gerade ist kein Player ausgewählt. Starte einmal Musik in Music Assistant.")
        return s

    def _titel(self, t: Any) -> dict[str, Any]:
        album = getattr(t, "album", None)
        return {
            "uri": t.uri,
            "type": str(getattr(t.media_type, "value", t.media_type)),
            "title": t.name,
            "version": getattr(t, "version", "") or "",
            "artist": ", ".join(a.name for a in getattr(t, "artists", None) or []) or getattr(t, "owner", None) or "",
            "album": getattr(album, "name", None) or "",
            "album_uri": getattr(album, "uri", None),
            "artist_uri": next((a.uri for a in getattr(t, "artists", None) or []), None),
            "duration": getattr(t, "duration", None),
            "image": self._bild(t) or (self._bild(album) if album else None),
        }

    def _bild(self, x: Any) -> str | None:
        with contextlib.suppress(Exception):
            return self._z.mass.get_media_item_image_url(x, size=160)
        return None

    # ---------- Suchen und Stöbern ----------
    async def suche(self, text: str, mehr: bool = False, eigene: bool = False) -> dict[str, Any]:
        """Titel zuerst, dazu Interpreten, Alben und Playlists.

        Spotify gibt höchstens zehn Treffer je Anfrage. Mehr dauert Sekunden, zu langsam für die Suche beim Tippen.
        """
        m = self._mass()
        if eigene:  # nur die eigene Bibliothek, antwortet sofort
            r = await m.music.search(text.strip(), ["track", "playlist"], limit=10, library_only=True)
            return {
                "tracks": [self._titel(t) for t in r.tracks if getattr(t, "available", True) is not False],
                "playlists": [self._titel(x) for x in r.playlists if not self._eingebaut(x)],
            }
        r = await m.music.search(text.strip(), ["track"] if mehr else ["track", "artist", "album", "playlist"], limit=30 if mehr else 10)
        titel, gesehen = [], set()
        for t in r.tracks:
            if getattr(t, "available", True) is False:
                continue
            d = self._titel(t)
            if (k := (_name(d["title"]), _name(d["artist"]), _name(d["version"]))) not in gesehen:
                gesehen.add(k)
                titel.append(d)
        nach = lambda d: bool(_NACHGEMACHT.search(f"{d['title']} {d['version']} {d['artist']} {d['album']}")) and not _NACHGEMACHT.search(text)  # noqa: E731
        lang = lambda d: (d["duration"] or 0) > 900  # noqa: E731 - Mixe und Hörspiele
        titel.sort(key=lambda d: (nach(d), lang(d)))
        return {
            "tracks": titel,
            "artists": [self._titel(x) for x in list(r.artists)[:8]],
            "albums": [self._titel(x) for x in list(r.albums)[:8]],
            "playlists": [self._titel(x) for x in list(r.playlists)[:8]],
        }

    @staticmethod
    def _eingebaut(x: Any) -> bool:
        orte = [getattr(p, "provider_domain", "") for p in getattr(x, "provider_mappings", None) or []]
        return bool(orte) and all(o == "builtin" for o in orte)

    async def start(self) -> dict[str, Any]:
        """Anregungen, solange noch nichts gesucht wird."""
        m, listen = self._mass(), []
        try:
            listen = await m.music.get_library_playlists(limit=60, sort_field="last_played", sort_direction="desc")
        except Exception as err:  # noqa: BLE001 - ältere Server kennen die Sortierung nicht
            _LOGGER.debug("Playlists: %s", err)
            with contextlib.suppress(Exception):
                listen = await m.music.get_library_playlists(limit=60)
        # Music Assistant legt selbst Listen wie „500 Random tracks“ an, die helfen Gästen nicht
        return {"playlists": [self._titel(x) for x in listen if not self._eingebaut(x)]}

    async def _playlist(self, kennung: str, anbieter: str) -> list[Any]:
        """Alle Titel einer Playlist. Music Assistant gibt sie seitenweise heraus."""
        hole = self._mass().music.get_playlist_tracks
        titel = list(await hole(kennung, anbieter))
        while titel and len(titel) < HOECHSTENS:
            seite = await hole(kennung, anbieter, limit=SEITE, offset=len(titel))
            titel += seite
            if len(seite) < SEITE:
                break
        return titel[:HOECHSTENS]

    async def oeffne(self, uri: str) -> dict[str, Any]:
        """Titel eines Albums, einer Playlist oder eines Interpreten."""
        m = self._mass()
        x = await m.music.get_item_by_uri(uri)
        art = str(getattr(x.media_type, "value", x.media_type))
        hole = {"album": m.music.get_album_tracks, "playlist": self._playlist, "artist": m.music.get_artist_tracks}.get(art)
        if hole is None:
            raise HomeAssistantError("Das lässt sich nicht öffnen")
        titel = [self._titel(t) for t in (await hole(x.item_id, x.provider)) if getattr(t, "available", True) is not False]
        if art == "artist" and not titel:  # manche Dienste geben die Titel eines Interpreten nur über die Suche her
            r = await m.music.search(x.name, ["track"], limit=20)
            titel = [self._titel(t) for t in r.tracks if any(_name(a.name) == _name(x.name) for a in getattr(t, "artists", None) or [])]
        return {"item": self._titel(x), "tracks": titel}

    # ---------- Warteschlange ----------
    async def _lade(self, s: Any, voraus: int = VORAUS) -> tuple[int, int, list[Any]]:
        """Nummer des laufenden Titels, Nummer des ersten geladenen und die Titel ab dort."""
        jetzt = s.current_index if s.current_index is not None else -1
        ab = max(0, jetzt - ZURUECK)
        return jetzt, ab, await self._mass().player_queues.get_queue_items(s.queue_id, limit=voraus + ZURUECK + 1, offset=ab)

    @staticmethod
    def _ist_da(s: Any) -> int:
        """Bis hierhin hat der Player die Titel schon geladen, daran lässt sich nichts mehr ändern."""
        return max(s.current_index if s.current_index is not None else -1, s.index_in_buffer if s.index_in_buffer is not None else -1)

    def _letzter_wunsch(self, kommt: list[Any]) -> int:
        """Stelle des letzten Wunsches im vorderen Block, sonst -1. Ein weit nach hinten gezogener Wunsch zählt nicht."""
        letzter, luecke = -1, 0
        for i, q in enumerate(kommt):
            if q.queue_item_id in self._ids:
                letzter, luecke = i, 0
            else:
                luecke += 1
                if luecke > LUECKE:
                    break
        return letzter

    async def liste(self) -> dict[str, Any]:
        """Für die Anzeige."""
        s = self._schlange()
        jetzt, ab, alle = await self._lade(s)
        fest = self._ist_da(s)

        def zeile(i: int, q: Any) -> dict[str, Any]:
            d = self._titel(q.media_item) if q.media_item else {"uri": None, "title": q.name, "artist": "", "version": "", "duration": q.duration, "image": self._bild(q)}
            return d | {"id": q.queue_item_id, "duration": q.duration or d["duration"], "wish": q.queue_item_id in self._ids, "locked": i <= fest}

        reihe = [(ab + n, q) for n, q in enumerate(alle)]
        lauf, kommt = next((q for i, q in reihe if i == jetzt), None), next((q for i, q in reihe if i > jetzt), None)
        self.danach = (lauf.queue_item_id, kommt.name) if lauf and kommt else None
        return {
            "player": s.display_name,
            "volume": self._z.musik.laut(),
            "playing": str(getattr(s.state, "value", s.state)) == "playing",
            "current": next((zeile(i, q) for i, q in reihe if i == jetzt), None),
            "elapsed": s.corrected_elapsed_time,
            "next": [zeile(i, q) for i, q in reihe if i > jetzt],
            "played": [zeile(i, q) for i, q in reihe if i < jetzt],
            "more": max(0, s.items - ab - len(alle)),
        }

    async def tu(self, action: str, uri: str | None = None, id: str | None = None, after: str | None = None, where: str = "wishes", items: list[str] | None = None) -> dict[str, Any]:  # noqa: A002
        """Einen Befehl ausführen, immer einer nach dem anderen."""
        async with self._schloss:
            m, s = self._mass(), self._schlange()
            neu: list[str] = []
            if action in ("add", "play", "replace"):
                if not uri:
                    raise HomeAssistantError("Es fehlt, was gespielt werden soll")
                if action == "add":
                    neu = await self._stelle_an(m, s, uri, where)
                else:
                    await m.player_queues.play_media(s.queue_id, uri, action)
            elif action == "remove" and items:  # eine ganze Playlist wieder herausnehmen
                fest = self._ist_da(s)
                _, ab, alle = await self._lade(s, 2 * HOECHSTENS)
                for kennung in [q.queue_item_id for n, q in enumerate(alle) if ab + n > fest and q.queue_item_id in set(items)]:
                    await m.player_queues.delete_item(s.queue_id, kennung)
            elif not id:
                raise HomeAssistantError("Es fehlt, welcher Titel gemeint ist")
            elif action == "remove":
                await self._pruefe_fest(m, s, id)
                await m.player_queues.delete_item(s.queue_id, id)
            elif action == "move":
                await self._verschiebe(m, s, id, after)
            return {"ids": neu, "queue": await self.liste()}

    async def _pruefe_fest(self, m: Any, s: Any, kennung: str) -> tuple[int, int, list[Any]]:
        jetzt, ab, alle = await self._lade(s)
        stelle = next((ab + n for n, q in enumerate(alle) if q.queue_item_id == kennung), None)
        if stelle is None:
            raise HomeAssistantError("Dieser Titel steht nicht mehr in der Warteschlange")
        if stelle <= self._ist_da(s):
            raise HomeAssistantError("Dieser Titel ist schon dran und lässt sich nicht mehr ändern")
        return stelle, ab, alle

    async def _stelle_an(self, m: Any, s: Any, uri: str, wo: str) -> list[str]:
        leer = not s.items or s.current_index is None or s.ended
        # Eine lange Playlist reicht weit über das hinaus, was sonst geladen wird
        voraus = VORAUS if "track/" in uri else 2 * HOECHSTENS
        _, _, vorher = await self._lade(s, voraus)
        bekannt = {q.queue_item_id for q in vorher}
        await m.player_queues.play_media(s.queue_id, uri, "play" if leer else "next")
        s = self._schlange()
        for _ in range(10):  # die Liste kommt einen Moment nach dem Befehl
            jetzt, ab, alle = await self._lade(s, voraus)
            if neu := [q.queue_item_id for q in alle if q.queue_item_id not in bekannt]:
                break
            await asyncio.sleep(0.2)
        else:
            return []
        if wo == "wishes" and not leer:
            kommt = [q for n, q in enumerate(alle) if ab + n > jetzt]
            erste = next(i for i, q in enumerate(kommt) if q.queue_item_id in neu)
            letzter = self._letzter_wunsch([q for q in kommt if q.queue_item_id not in neu])
            # „next“ hat die neuen Titel nach vorne gesetzt, sie gehören aber hinter den letzten Wunsch.
            # Verschoben wird die kürzere Seite: die neuen Titel nach hinten oder die alten davor nach vorne.
            davor = [q.queue_item_id for q in kommt[erste + len(neu) :]][: letzter - erste + 1] if letzter >= erste else []
            if len(davor) < len(neu):
                for kennung in davor:
                    await m.player_queues.move_item(s.queue_id, kennung, -len(neu))
            elif davor:
                for kennung in neu:
                    await m.player_queues.move_item(s.queue_id, kennung, len(davor) + len(neu) - 1)
        # Ganze Alben und Playlists sind kein Wunsch: Einzelne Lieder kommen auch später noch davor dran
        if len(neu) == 1:
            self._ids = [*self._ids, *neu][-300:]
            await self._z.merke(wuensche=self._ids)
        return neu

    async def _verschiebe(self, m: Any, s: Any, kennung: str, nach: str | None) -> None:
        stelle, ab, alle = await self._pruefe_fest(m, s, kennung)
        rest = [q.queue_item_id for q in alle if q.queue_item_id != kennung]
        frei = self._ist_da(s) + 1
        if nach is None:
            ziel = frei
        elif nach in rest:
            ziel = max(frei, ab + rest.index(nach) + 1)
        else:
            raise HomeAssistantError("Die Warteschlange hat sich gerade geändert. Versuch es noch einmal.")
        if ziel != stelle:
            # 0 hieße für Music Assistant „ganz nach vorne“, deshalb nur echte Verschiebungen senden
            await m.player_queues.move_item(s.queue_id, kennung, ziel - stelle)
        if kennung not in self._ids:  # nach vorne gezogen heißt gewünscht
            kommt = [alle[i] for i in range(len(alle)) if ab + i >= frei]
            if ziel - frei <= self._letzter_wunsch([q for q in kommt if q.queue_item_id != kennung]) + 1:
                self._ids = [*self._ids, kennung][-300:]
                await self._z.merke(wuensche=self._ids)
