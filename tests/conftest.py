"""Nachgebautes Gerät: HTTP und UDP wie in der Firmware."""

import asyncio
import json
import re
import time
from pathlib import Path

import pytest
from aiohttp import web
from aiohttp.test_utils import TestServer

pytest_plugins = "pytest_homeassistant_custom_component"
WURZEL = Path(__file__).parent.parent


def _json(datei: str) -> dict:
    return json.loads(re.search(r'R"JSON\((.*)\)JSON"', (WURZEL / "leskalight" / datei).read_text(), re.S)[1])


class GeraetAttrappe(asyncio.DatagramProtocol):
    def __init__(self) -> None:
        self.party, self.rig = _json("standard_show.h"), _json("standard_rig.h")
        self.shows = {"Party": self.party}
        self.befehle: list[dict] = []
        self.pakete: list[tuple[float, dict]] = []
        self.versatz = -time.monotonic() * 1000 + 5_000
        self.set = {"energy": "auto", "source": "auto", "change": 32, "strobe": True, "palette": "", "lead": 40, "master": 1.0, "fog": False, "show": "Party"}
        self.modus, self.blackout, self.cue, self.titel = "auto", False, "Welle", ""

    def ms(self) -> float:
        return time.monotonic() * 1000 + self.versatz

    def connection_made(self, transport) -> None:
        self.weg = transport

    def datagram_received(self, data, addr) -> None:
        assert len(data) < 1450, f"Paket zu gross: {len(data)}"
        d = json.loads(data)
        if "ping" in d:
            self.weg.sendto(json.dumps({"pong": d["ping"], "ms": self.ms()}).encode(), addr)
        else:
            self.pakete.append((self.ms(), d))

    def live(self) -> dict:
        return {
            "mode": self.modus, "blackout": self.blackout, "set": self.set, "beat": 1.0, "bpm": 124.0, "src": "tempo", "maBeat": False, "ma": False,
            "title": self.titel, "artist": "", "locked": False, "sure": 0, "mic": False, "music": False, "level": 0, "volts": 0, "loud": 0,
            "cue": self.cue, "part": "groove", "energy": 0.5, "pal": "Ozean", "album": False,
            "out": [[f["id"], 0.5, 1, 0, 0, 0, 0, 0, 0, 0] for f in self.rig["fixtures"]],
        }

    async def bearbeite(self, req: web.Request) -> web.Response:
        pfad = req.path.removeprefix("/api/")
        if req.method == "GET":
            s = self.shows[self.set["show"]]
            return web.json_response({
                "live": self.live, "rig": lambda: self.rig,
                "status": lambda: {"id": "AA:BB:CC:DD:EE:FF", "version": "0.4.1", "ip": "127.0.0.1"},
                "show/file": lambda: self.shows[req.query.get("name", "Party")],
                "show": lambda: {
                    "shows": list(self.shows), "name": s["name"], "cues": list(s["cues"]), "palettes": [{"name": k, "colors": v} for k, v in s["palettes"].items()],
                    "words": [[w, b["cue"], b["beats"]] for b in s["bumps"].values() for w in b["words"]],
                },
            }[pfad]())
        assert req.headers["X-LeskaLight"]
        d = await req.json()
        if pfad == "show":
            for c in d["cues"].values():
                for r in c:
                    if r.get("movement", {}).get("effect") == "laser":
                        return web.json_response({"error": "Unbekannte Bewegung in X"}, status=400)
            self.shows[d["name"]] = d
            self.set["show"] = d["name"]
        elif pfad == "show/delete":
            del self.shows[d["name"]]
            self.set["show"] = "Party"
        else:
            self.befehle.append(d)
            self.set |= d.get("set", {})
            self.modus = d.get("mode", self.modus)
            self.blackout = d.get("blackout", self.blackout)
            self.cue = d.get("cue", self.cue)
            if "track" in d:
                self.titel = d["track"]["title"]
            if "ids" in d:
                self.modus = "manual"
        return web.json_response({})


@pytest.fixture(autouse=True, scope="session")
def mock_bluetooth_adapters():
    """Bluetooth brauchen wir nicht, der Ersatz passt nicht zu jeder Version."""


@pytest.fixture(autouse=True)
def _eigene_integration(enable_custom_integrations):
    """custom_components laden."""


@pytest.fixture
async def geraet(socket_enabled, monkeypatch):
    g = GeraetAttrappe()
    app = web.Application()
    app.router.add_route("*", "/api/{pfad:.*}", g.bearbeite)
    server = TestServer(app, host="127.0.0.1")
    await server.start_server()
    udp, _ = await asyncio.get_running_loop().create_datagram_endpoint(lambda: g, local_addr=("127.0.0.1", 0))
    monkeypatch.setattr("custom_components.leskalight.zentrale.UDP_PORT", udp.get_extra_info("sockname")[1])
    g.host = f"127.0.0.1:{server.port}"
    yield g
    udp.close()
    await server.close()
