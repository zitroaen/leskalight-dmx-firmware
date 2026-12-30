"""UDP zum Gerät: Uhren abgleichen und den Fahrplan schicken."""

from __future__ import annotations

import asyncio
import json
import time
from collections import deque
from typing import Any


def jetzt_us() -> int:
    """Eigene Uhr in Mikrosekunden."""
    return time.monotonic_ns() // 1000


class Sendezeit(asyncio.DatagramProtocol):
    """Kennt die Uhr des Geräts. Der Umweg mit der kürzesten Laufzeit ist der genaueste."""

    def __init__(self) -> None:
        self._weg: asyncio.DatagramTransport | None = None
        self._offen: dict[int, int] = {}
        self._nr = 0
        self._proben: deque[tuple[int, float, float]] = deque(maxlen=40)  # (wann, Laufzeit ms, Versatz ms)

    def connection_made(self, transport: asyncio.BaseTransport) -> None:
        """Bereit."""
        self._weg = transport  # type: ignore[assignment]

    def error_received(self, exc: Exception) -> None:
        """Gerät gerade nicht erreichbar, das merkt der Abgleich von selbst."""

    def datagram_received(self, data: bytes, addr: Any) -> None:
        """Antwort auf eine Zeitfrage."""
        ende = jetzt_us()
        try:
            d = json.loads(data)
            start = self._offen.pop(d["pong"])
            ms = float(d["ms"])
        except (ValueError, KeyError, TypeError):
            return
        if ms < self._letzte_ms - 5000:  # Gerät wurde neu gestartet
            self._proben.clear()
        self._letzte_ms = ms
        self._proben.append((ende, (ende - start) / 1000, ms - (start + ende) / 2000))

    _letzte_ms = 0.0

    def frage(self) -> None:
        """Nach der Uhrzeit des Geräts fragen."""
        self._nr = (self._nr + 1) & 0x7FFFFFFF
        self._offen[self._nr] = jetzt_us()
        for alt in [n for n in self._offen if n < self._nr - 20]:
            del self._offen[alt]
        self._schicke({"ping": self._nr})

    @property
    def bereit(self) -> bool:
        """Uhren sind abgeglichen und die Antworten frisch."""
        return len(self._proben) >= 3 and jetzt_us() - self._proben[-1][0] < 15_000_000

    @property
    def laufzeit(self) -> float | None:
        """Kürzeste Laufzeit in Millisekunden."""
        return min((p[1] for p in self._proben), default=None)

    def ms(self, us: int) -> int:
        """Eigene Zeit in Millisekunden der Geräteuhr."""
        return round(us / 1000 + min(self._proben, key=lambda p: p[1])[2])

    def _schicke(self, d: dict[str, Any]) -> None:
        if self._weg and not self._weg.is_closing():
            self._weg.sendto(json.dumps(d, separators=(",", ":"), ensure_ascii=False).encode())

    def fahrplan(self, spielt: bool, bpm: float = 120, schlaege=(), bilder=(), einwuerfe=()) -> None:
        """Den nächsten Abschnitt schicken. Jedes Paket ist vollständig, ein verlorenes schadet nicht."""
        if not spielt:
            self._schicke({"play": 0})
            return
        self._schicke(
            {
                "play": 1,
                "bpm": round(bpm, 2),
                "beats": [[self.ms(t), n] for t, n in schlaege],
                "frames": [[self.ms(b.zeit), b.teil, round(b.energie, 2), round(b.bass, 2), round(b.pegel, 2)] for b in bilder],
                "bumps": [[self.ms(t), c, n] for t, c, n in einwuerfe],
            }
        )

    def schliesse(self) -> None:
        """Fertig."""
        if self._weg:
            self._weg.close()


async def verbinde(host: str, port: int) -> Sendezeit:
    """UDP-Verbindung zum Gerät öffnen."""
    _, p = await asyncio.get_running_loop().create_datagram_endpoint(Sendezeit, remote_addr=(host, port))
    return p
