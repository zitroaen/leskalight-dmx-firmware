"""Zweiter Versuch für Songtexte: Music Assistant verlangt bei LRCLIB genau passendes Album und Länge und findet deshalb oft nichts."""

from __future__ import annotations

import re
from typing import Any

from aiohttp import ClientSession, ClientTimeout

ADRESSE = "https://lrclib.net/api/search"
# Zusätze wie „(Remastered 2011)“ oder „- Radio Edit“ stehen in der Datenbank oft anders
_ZUSATZ = re.compile(r"\s*(?:[(\[][^)\]]*[)\]]|\s-\s.*(?:edit|remaster|version|mix|live|mono|stereo).*)\s*$", re.IGNORECASE)


def waehle(treffer: Any, dauer: float) -> str | None:
    """Text mit Zeitmarken, dessen Titellänge am besten passt. Mehr als drei Sekunden daneben ist eine andere Fassung."""
    gut = [
        (abs(t["duration"] - dauer), i, t["syncedLyrics"])
        for i, t in enumerate(treffer if isinstance(treffer, list) else [])
        if isinstance(t, dict) and t.get("syncedLyrics") and isinstance(t.get("duration"), int | float) and abs(t["duration"] - dauer) <= 3
    ]
    return min(gut)[2] if gut else None


async def suche(sitzung: ClientSession, titel: str, interpret: str, dauer: float) -> str | None:
    """LRC-Text suchen, erst mit dem vollen Titel, dann ohne Zusätze."""
    kurz = _ZUSATZ.sub("", titel)
    for t in dict.fromkeys((titel, kurz)):
        if not t:
            continue
        async with sitzung.get(
            ADRESSE,
            params={"track_name": t, "artist_name": interpret},
            headers={"User-Agent": "LeskaLight (https://github.com/zitroaen/leskalight-dmx-firmware)"},
            timeout=ClientTimeout(total=12),
        ) as r:
            if r.status == 200 and (lrc := waehle(await r.json(), dauer)):
                return lrc
    return None
