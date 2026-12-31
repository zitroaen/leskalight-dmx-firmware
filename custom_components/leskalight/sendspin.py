"""Als Lichtgerät bei Music Assistant anmelden (Sendspin). Es kommen nur Musikdaten an, kein Ton."""

from __future__ import annotations

import asyncio
import contextlib
import logging
from collections.abc import Callable
from pathlib import Path
from typing import TYPE_CHECKING, Any, Protocol


from .const import SPEKTRUM, VERSION

if TYPE_CHECKING:
    from aiosendspin.client import SendspinClient

# aiosendspin wird erst beim Benutzen geladen. So lässt sich die Integration auch prüfen, bevor das Paket installiert ist.

_LOGGER = logging.getLogger(__name__)

GETRENNT, FREIGABE, VERBUNDEN = "getrennt", "wartet_auf_freigabe", "verbunden"


class Empfaenger(Protocol):
    """Wer die Musikdaten bekommt."""

    def strom_start(self, mit_takt: bool) -> None: ...
    def strom_leeren(self) -> None: ...
    def strom_ende(self) -> None: ...
    def rahmen(self, rahmen: list[Any]) -> None: ...
    def farben(self, farbe: Any) -> None: ...
    def titeldaten(self, daten: Any) -> None: ...
    def zustand(self, zustand: str) -> None: ...


def neue_identitaet() -> str:
    """Schlüssel, an dem Music Assistant dieses Gerät wiedererkennt."""
    from aiosendspin.noise.keys import Identity  # noqa: PLC0415

    return Identity.generate().private_bytes.hex()


class Verbindung:
    """Hält die Verbindung und baut sie nach Fehlern neu auf."""

    def __init__(self, session: Any, url: str, name: str, identitaet: str, speicher: Path, empfaenger: Empfaenger) -> None:
        from aiosendspin.noise.keys import Identity  # noqa: PLC0415

        self._session, self._url, self._name = session, url, name
        self._ident = Identity.from_private_bytes(bytes.fromhex(identitaet))
        self._speicher, self._an = speicher, empfaenger
        self._client: SendspinClient | None = None
        self.zustand = GETRENNT
        self.fehler: str | None = None

    @property
    def client_id(self) -> str:
        """Kennung, zugleich die Player-ID in Music Assistant."""
        return self._ident.peer_id

    def eigene_zeit(self, server_us: int) -> int | None:
        """Zeitpunkt des Servers auf der eigenen Uhr, None solange die Uhren nicht abgeglichen sind."""
        c = self._client
        if c is None or not c.is_time_synchronized():
            return None
        return c.compute_play_time(server_us) - c.now_us()

    def position(self) -> int | None:
        """Stelle im Titel in Millisekunden."""
        return self._client.current_track_position() if self._client else None

    def _melde(self, zustand: str) -> None:
        if zustand != self.zustand:
            self.zustand = zustand
            self._an.zustand(zustand)

    async def _baue(self) -> SendspinClient:
        from aiosendspin.client import SendspinClient  # noqa: PLC0415
        from aiosendspin.models.core import DeviceInfo  # noqa: PLC0415
        from aiosendspin.models.visualizer import ClientHelloVisualizerSpectrum, ClientHelloVisualizerSupport, VisualizerStatePayload  # noqa: PLC0415
        from aiosendspin.noise.trust_store import FileClientPairingStore  # noqa: PLC0415
        from aiosendspin.models.types import Roles  # noqa: PLC0415

        c = SendspinClient(
            self._ident,
            self._name,
            [Roles.VISUALIZER, Roles.COLOR, Roles.METADATA],
            pairing_store=await FileClientPairingStore.open(self._speicher),
            device_info=DeviceInfo(product_name="LeskaLight DMX", manufacturer="LeskaLight", software_version=VERSION),
            visualizer_support=ClientHelloVisualizerSupport(buffer_capacity=262_144),
            # Ohne "loudness": die rechnet Music Assistant so aufwendig, dass der Ton stocken kann
            visualizer_state=VisualizerStatePayload(types=["beat", "spectrum"], rate_max=20, spectrum=ClientHelloVisualizerSpectrum(**SPEKTRUM)),
            session=self._session,
        )
        # So genügt in Music Assistant ein Klick auf „Erlauben“. Es gibt weder Mikrofon noch Tonausgabe.
        await c.set_unpaired_access(enabled=True)
        return c

    def _hoere(self, c: SendspinClient, zu: asyncio.Event) -> list[Callable[[], None]]:
        an = self._an

        def start(n: Any) -> None:
            if (v := n.payload.visualizer) is not None:
                an.strom_start("beat" in v.types)

        def nur(f: Callable[[], None]) -> Callable[[Any], None]:
            return lambda rollen: f() if rollen is None or "visualizer" in rollen else None

        return [
            c.add_stream_start_listener(start),
            c.add_stream_end_listener(nur(an.strom_ende)),
            c.add_stream_clear_listener(nur(an.strom_leeren)),
            c.add_visualizer_listener(an.rahmen),
            c.add_color_listener(lambda p: an.farben(getattr(p, "color", None))),
            c.add_metadata_listener(lambda p: an.titeldaten(getattr(p, "metadata", None))),
            c.add_disconnect_listener(zu.set),
        ]

    async def laufe(self) -> None:
        """Dauerhaft verbinden, bis die Aufgabe abgebrochen wird."""
        from aiosendspin.models.types import GoodbyeReason  # noqa: PLC0415

        warte = 5
        while True:
            zu, ab = asyncio.Event(), []
            try:
                self._client = c = await self._baue()
                ab = self._hoere(c, zu)
                await c.connect(self._url)
                self.fehler, warte = None, 5
                while not zu.is_set():
                    aktiv = getattr(getattr(c, "_admitted_connection", None), "_active_roles", True)
                    self._melde(VERBUNDEN if aktiv else FREIGABE)
                    with contextlib.suppress(TimeoutError):
                        await asyncio.wait_for(zu.wait(), 2)
            except Exception as err:  # noqa: BLE001 - egal was schiefgeht, neu versuchen
                self.fehler = str(err) or type(err).__name__
                _LOGGER.debug("Sendspin %s: %s", self._url, self.fehler)
            finally:
                for f in ab:
                    f()
                self._an.strom_ende()
                self._melde(GETRENNT)
                client, self._client = self._client, None
                if client:
                    with contextlib.suppress(Exception):
                        await client.disconnect(GoodbyeReason.RESTART)
            await asyncio.sleep(warte)
            warte = min(60, warte * 2)
