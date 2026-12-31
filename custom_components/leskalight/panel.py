"""Lichtpult: eigene Seite in Home Assistant für die Bedienung während einer Party."""

from __future__ import annotations

import logging
from pathlib import Path
from typing import Any

import voluptuous as vol
from aiohttp import web
from homeassistant.components import websocket_api
from homeassistant.components.http import KEY_HASS, HomeAssistantView
from homeassistant.core import HomeAssistant
from homeassistant.exceptions import HomeAssistantError

from .const import DOMAIN
from .geraet import GeraetFehler
from .raumlicht import EINSTELLUNG as RAUM
from .tv import EINSTELLUNG, Daten, Seite
from .wuensche import BEFEHL

_LOGGER = logging.getLogger(__name__)
DATEIEN = Path(__file__).parent / "frontend"
PFAD = "leskalight-pult"


async def melde_an(hass: HomeAssistant) -> None:
    """Seite und Befehle anmelden."""
    for befehl in (ws_live, ws_send, ws_music, ws_lyrics, ws_tv, ws_room, ws_search, ws_browse, ws_queue, ws_queue_do):
        websocket_api.async_register_command(hass, befehl)
    if "frontend" not in hass.config.components:
        return
    from homeassistant.components import frontend, panel_custom  # noqa: PLC0415
    from homeassistant.components.http import StaticPathConfig  # noqa: PLC0415

    stand = await hass.async_add_executor_job(lambda: max(int(p.stat().st_mtime) for p in DATEIEN.iterdir()))
    try:
        # Je Stand eine eigene Adresse, damit iPad und Browser nie eine alte Fassung behalten
        await hass.http.async_register_static_paths([StaticPathConfig(f"/{DOMAIN}_pult/{stand}", str(DATEIEN), True)])
    except RuntimeError:  # nach einem Austausch im laufenden Betrieb schon da
        _LOGGER.debug("Pfad fürs Lichtpult war schon angemeldet")
    for seite in (App(f"/{DOMAIN}_pult/{stand}"), Seite(f"/{DOMAIN}_pult/{stand}"), Daten(f"/{DOMAIN}_pult/{stand}", _zentrale_oder_nichts)):
        try:
            hass.http.register_view(seite)
        except RuntimeError:
            _LOGGER.debug("%s war schon angemeldet", seite.url)
    frontend.async_remove_panel(hass, PFAD, warn_if_unknown=False)
    await panel_custom.async_register_panel(
        hass, PFAD, "leskalight-pult", "Lichtpult", "mdi:spotlight-beam", module_url=f"/{DOMAIN}_pult/{stand}/pult.js", embed_iframe=False
    )


class App(HomeAssistantView):
    """Das Lichtpult als Vollbild-App für den Home-Bildschirm. Die Seite selbst ist leer, Daten gibt es erst nach der Anmeldung."""

    url = "/leskalight-app"
    name = "leskalight:app"
    requires_auth = False

    def __init__(self, stand: str) -> None:
        self._stand = stand

    async def get(self, request: web.Request) -> web.Response:
        """Seite ausliefern."""
        text = await request.app[KEY_HASS].async_add_executor_job((DATEIEN / "app.html").read_text, "utf-8")
        return web.Response(text=text.replace("@STAND@", self._stand), content_type="text/html", headers={"Cache-Control": "no-store"})


def _zentrale_oder_nichts(hass: HomeAssistant) -> Any | None:
    return next((e.runtime_data for e in hass.config_entries.async_loaded_entries(DOMAIN)), None)


def _zentrale(hass: HomeAssistant) -> Any:
    if (z := _zentrale_oder_nichts(hass)) is not None:
        return z
    raise HomeAssistantError("LeskaLight ist nicht erreichbar")


async def _antworte(connection: websocket_api.ActiveConnection, nummer: int, arbeit: Any) -> None:
    try:
        connection.send_result(nummer, await arbeit)
    except (GeraetFehler, HomeAssistantError) as err:
        connection.send_error(nummer, "leskalight", str(err))
    except Exception as err:  # noqa: BLE001 - Meldungen von Music Assistant zeigen
        connection.send_error(nummer, "leskalight", str(err) or type(err).__name__)


@websocket_api.websocket_command({vol.Required("type"): f"{DOMAIN}/live", vol.Optional("all", default=False): bool})
@websocket_api.async_response
async def ws_live(hass: HomeAssistant, connection: websocket_api.ActiveConnection, msg: dict[str, Any]) -> None:
    """Was gerade leuchtet und spielt."""

    async def lies() -> dict[str, Any]:
        z = _zentrale(hass)
        d = {"live": await z.live_jetzt(), "music": z.musik.stand(), "tv": z.tv.kurz()}
        if msg["all"]:
            d |= {"rig": z.rig, "show": z.show}
        return d

    await _antworte(connection, msg["id"], lies())


@websocket_api.websocket_command({vol.Required("type"): f"{DOMAIN}/lyrics"})
@websocket_api.async_response
async def ws_lyrics(hass: HomeAssistant, connection: websocket_api.ActiveConnection, msg: dict[str, Any]) -> None:
    """Songtext des laufenden Titels mit Zeitmarken."""

    async def lies() -> dict[str, Any]:
        return _zentrale(hass).liedtext

    await _antworte(connection, msg["id"], lies())


@websocket_api.websocket_command({vol.Required("type"): f"{DOMAIN}/send", vol.Required("data"): dict})
@websocket_api.async_response
async def ws_send(hass: HomeAssistant, connection: websocket_api.ActiveConnection, msg: dict[str, Any]) -> None:
    """Anweisung ans Gerät."""

    async def tu() -> None:
        await _zentrale(hass).geraet.live(**msg["data"])

    await _antworte(connection, msg["id"], tu())


@websocket_api.websocket_command(
    {
        vol.Required("type"): f"{DOMAIN}/music",
        vol.Required("action"): vol.In(["next", "previous", "play_pause", "volume", "crossfade"]),
        vol.Optional("value"): vol.Any(bool, vol.All(vol.Coerce(int), vol.Range(0, 100))),
    }
)
@websocket_api.async_response
async def ws_music(hass: HomeAssistant, connection: websocket_api.ActiveConnection, msg: dict[str, Any]) -> None:
    """Musik steuern."""

    async def tu() -> None:
        await _zentrale(hass).musik.tu(msg["action"], msg.get("value"))

    await _antworte(connection, msg["id"], tu())


@websocket_api.websocket_command(
    {
        vol.Required("type"): f"{DOMAIN}/tv",
        vol.Optional("set"): EINSTELLUNG,
        vol.Optional("allow"): str,
        vol.Optional("forget", default=False): bool,
        vol.Optional("run"): bool,
        vol.Optional("preview", default=False): bool,
        vol.Optional("preview_clock", default=False): bool,
        vol.Optional("show"): vol.In(["text", "uhr"]),
    }
)
@websocket_api.async_response
async def ws_tv(hass: HomeAssistant, connection: websocket_api.ActiveConnection, msg: dict[str, Any]) -> None:
    """Fernseher einstellen und koppeln."""

    async def tu() -> dict[str, Any]:
        tv = _zentrale(hass).tv
        if "set" in msg:
            await tv.stelle(msg["set"])
        if "allow" in msg and not await tv.erlaube(msg["allow"]):
            raise HomeAssistantError("Dieser Code ist abgelaufen")
        if msg["forget"]:
            await tv.vergiss()
        if msg["preview"]:
            tv.probe += 1
        if msg["preview_clock"]:
            tv.probe_uhr += 1
        if "show" in msg:
            tv.zeige(msg["show"])
        if "run" in msg:
            if msg["run"]:
                tv.starte(hass)
            else:
                await tv.beende(hass)
        return tv.stand(hass)

    await _antworte(connection, msg["id"], tu())


@websocket_api.websocket_command({vol.Required("type"): f"{DOMAIN}/room", vol.Optional("set"): RAUM})
@websocket_api.async_response
async def ws_room(hass: HomeAssistant, connection: websocket_api.ActiveConnection, msg: dict[str, Any]) -> None:
    """Zimmerlampen, die mitleuchten."""

    async def tu() -> dict[str, Any]:
        raum = _zentrale(hass).raum
        if "set" in msg:
            await raum.stelle(msg["set"])
        return raum.auswahl()

    await _antworte(connection, msg["id"], tu())


@websocket_api.websocket_command({vol.Required("type"): f"{DOMAIN}/search", vol.Required("text"): vol.All(str, vol.Length(min=2, max=120)), vol.Optional("more", default=False): bool, vol.Optional("own", default=False): bool})
@websocket_api.async_response
async def ws_search(hass: HomeAssistant, connection: websocket_api.ActiveConnection, msg: dict[str, Any]) -> None:
    """Musik suchen."""

    async def tu() -> dict[str, Any]:
        return await _zentrale(hass).wuensche.suche(msg["text"], msg["more"], msg["own"])

    await _antworte(connection, msg["id"], tu())


@websocket_api.websocket_command({vol.Required("type"): f"{DOMAIN}/browse", vol.Optional("uri"): vol.All(str, vol.Length(max=300))})
@websocket_api.async_response
async def ws_browse(hass: HomeAssistant, connection: websocket_api.ActiveConnection, msg: dict[str, Any]) -> None:
    """Album, Playlist oder Interpret öffnen, ohne Angabe die Startseite."""

    async def tu() -> dict[str, Any]:
        w = _zentrale(hass).wuensche
        return await (w.oeffne(msg["uri"]) if "uri" in msg else w.start())

    await _antworte(connection, msg["id"], tu())


@websocket_api.websocket_command({vol.Required("type"): f"{DOMAIN}/queue"})
@websocket_api.async_response
async def ws_queue(hass: HomeAssistant, connection: websocket_api.ActiveConnection, msg: dict[str, Any]) -> None:
    """Warteschlange."""

    async def tu() -> dict[str, Any]:
        return await _zentrale(hass).wuensche.liste()

    await _antworte(connection, msg["id"], tu())


@websocket_api.websocket_command({vol.Required("type"): f"{DOMAIN}/queue_do", **BEFEHL})
@websocket_api.async_response
async def ws_queue_do(hass: HomeAssistant, connection: websocket_api.ActiveConnection, msg: dict[str, Any]) -> None:
    """Warteschlange ändern."""

    async def tu() -> dict[str, Any]:
        return await _zentrale(hass).wuensche.tu(**{k: v for k, v in msg.items() if k not in ("id", "type", "item")} | ({"id": msg["item"]} if "item" in msg else {}))

    await _antworte(connection, msg["id"], tu())
