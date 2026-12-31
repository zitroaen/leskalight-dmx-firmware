import asyncio
import math
import struct
from pathlib import Path
from types import SimpleNamespace

import pytest
from aiohttp import web
from aiohttp.test_utils import TestServer
from aiosendspin.models.visualizer import BeatTiming
from aiosendspin.noise.keys import Identity
from aiosendspin.noise.trust_store import InMemoryServerPairingStore
from aiosendspin.server.audio import AudioFormat
from aiosendspin.server.roles.color.state import Color
from aiosendspin.server.server import SendspinServer
from homeassistant import config_entries
from homeassistant.exceptions import HomeAssistantError
from homeassistant.helpers import entity_registry as er
from homeassistant.util import dt as dt_util
from pytest_homeassistant_custom_component.common import MockConfigEntry

from custom_components.leskalight.const import DOMAIN
from custom_components.leskalight.sendspin import neue_identitaet

pytestmark = pytest.mark.parametrize("expected_lingering_timers", [True])


async def bis(bedingung, sek=12):
    async with asyncio.timeout(sek):
        while not bedingung():
            await asyncio.sleep(0.05)


async def freigeben(server, client_id):
    """Der Klick auf „Erlauben“, heißt je nach Version anders."""
    await (getattr(server, "approve_unpaired", None) or server.trust_unpaired)(client_id)


async def richte_ein(hass, geraet, **optionen):
    e = MockConfigEntry(domain=DOMAIN, unique_id="AA", data={"host": geraet.host, "identity": neue_identitaet()}, options=optionen)
    e.add_to_hass(hass)
    assert await hass.config_entries.async_setup(e.entry_id)
    await hass.async_block_till_done()
    return e


def eid(hass, plattform, schluessel):
    return er.async_get(hass).async_get_entity_id(plattform, DOMAIN, f"AA_{schluessel}")


async def test_einrichten(hass, geraet):
    r = await hass.config_entries.flow.async_init(DOMAIN, context={"source": config_entries.SOURCE_USER})
    r = await hass.config_entries.flow.async_configure(r["flow_id"], {"host": "127.0.0.1:1"})
    assert r["errors"] == {"base": "cannot_connect"}
    r = await hass.config_entries.flow.async_configure(r["flow_id"], {"host": f"http://{geraet.host}/"})
    assert r["type"] == "create_entry" and r["data"]["host"] == geraet.host
    await hass.async_block_till_done()


async def test_gefunden(hass, geraet):
    """Meldet sich das Gerät im Netz, bietet Home Assistant es an."""
    from ipaddress import ip_address

    from homeassistant.helpers.service_info.zeroconf import ZeroconfServiceInfo

    ip, port = geraet.host.split(":")
    info = ZeroconfServiceInfo(ip_address=ip_address(ip), ip_addresses=[ip_address(ip)], port=int(port), hostname="leskalight.local.", type="_leskalight._tcp.local.", name="leskalight._leskalight._tcp.local.", properties={})
    r = await hass.config_entries.flow.async_init(DOMAIN, context={"source": config_entries.SOURCE_ZEROCONF}, data=info)
    assert r["step_id"] == "confirm"
    r = await hass.config_entries.flow.async_configure(r["flow_id"], {})
    assert r["type"] == "create_entry" and r["result"].unique_id == "AA:BB:CC:DD:EE:FF"
    await hass.async_block_till_done()
    r = await hass.config_entries.flow.async_init(DOMAIN, context={"source": config_entries.SOURCE_ZEROCONF}, data=info)
    assert r["reason"] == "already_configured"


async def test_alte_firmware(hass, socket_enabled):
    app = web.Application()
    app.router.add_get("/", lambda _: web.Response(text="<h1>LeskaLight DMX</h1>", content_type="text/html"))

    async def weiter(_):
        raise web.HTTPFound("/")

    app.router.add_get("/api/status", weiter)
    t = TestServer(app, host="127.0.0.1")
    await t.start_server()
    r = await hass.config_entries.flow.async_init(DOMAIN, context={"source": config_entries.SOURCE_USER})
    r = await hass.config_entries.flow.async_configure(r["flow_id"], {"host": f"127.0.0.1:{t.port}"})
    assert r["errors"] == {"base": "old_firmware"}
    await t.close()


async def test_firmware_update(hass, geraet, monkeypatch):
    """Koppeln, übertragen, auf den Neustart warten, auch ausgelöst durch Pin 14."""
    monkeypatch.setattr("custom_components.leskalight.zentrale._lies_firmware", lambda: {"version": "0.5.9", "build": 9})
    monkeypatch.setattr("custom_components.leskalight.zentrale.NEUSTART", 0)
    monkeypatch.setattr("pathlib.Path.read_bytes", lambda s, alt=Path.read_bytes: b"F" * 200_000 if s.name == "leskalight-lolin32.bin" else alt(s))
    e = await richte_ein(hass, geraet)
    u = eid(hass, "update", "firmware")
    assert hass.states.get(u).state == "on" and hass.states.get(u).attributes["latest_version"] == "0.5.9"
    assert geraet.angebot["build"] == 9
    await hass.services.async_call("update", "install", {"entity_id": u}, blocking=True)
    assert geraet.build == 9 and hass.states.get(u).state == "off"
    geraet.build, geraet.wunsch, geraet.schluessel = 5, True, "ab" * 32  # neuer Schlüssel am Gerät, Pin 14 gedrückt
    await e.runtime_data.lade_stammdaten()
    await bis(lambda: geraet.build == 9)
    await bis(lambda: not e.runtime_data.installiert)


async def test_bedienung(hass, geraet):
    e = await richte_ein(hass, geraet)
    eintraege = er.async_entries_for_config_entry(er.async_get(hass), e.entry_id)
    print(sorted(x.entity_id for x in eintraege))
    assert len(eintraege) == 8 + 8 + 4 + 7 + 1 + 5 + 1
    ruf = hass.services.async_call

    async def tu(bereich, dienst, schluessel, **daten):
        await ruf(bereich, dienst, {"entity_id": eid(hass, bereich, schluessel), **daten}, blocking=True)
        return geraet.befehle[-1]

    assert await tu("select", "select_option", "energy", option="full") == {"set": {"energy": "full"}}
    assert await tu("select", "select_option", "change", option="hold") == {"set": {"change": 0}}
    assert await tu("select", "select_option", "palette", option="Neon") == {"set": {"palette": "Neon"}}
    assert await tu("select", "select_option", "look", option="Ballyhoo") == {"cue": "Ballyhoo"}
    assert await tu("switch", "turn_on", "blackout") == {"blackout": True}
    assert await tu("button", "press", "next_look") == {"next": True}
    assert await tu("number", "set_value", "lead", value=-50) == {"set": {"lead": -50}}
    assert await tu("light", "turn_on", "show", brightness=128) == {"mode": "auto", "set": {"master": 0.502}}
    assert await tu("light", "turn_off", "show") == {"mode": "off"}
    assert await tu("light", "turn_on", "show", effect="Welle") == {"mode": "auto", "cue": "Welle"}
    assert await tu("light", "turn_on", "fixture_2", rgb_color=[0, 0, 255], brightness=255) == {"ids": [2], "dim": 1.0, "r": 0, "g": 0, "b": 1.0}
    await ruf(DOMAIN, "play_scene", {"look": "Feuer"}, blocking=True)
    assert geraet.befehle[-1] == {"scene": "Feuer", "beats": 8}
    await asyncio.sleep(0.5)
    await e.runtime_data.async_refresh()
    assert hass.states.get(eid(hass, "sensor", "bpm")).state == "124"
    assert hass.states.get(eid(hass, "sensor", "ma_status")).state == "kein_music_assistant"
    assert hass.states.get(eid(hass, "light", "show")).state == "off"  # Handbetrieb
    assert await hass.config_entries.async_unload(e.entry_id)


async def test_ki(hass, geraet):
    from homeassistant.core import SupportsResponse

    antworten = ['{"cues": {"Gold": [{"group": "mover", "movement": {"effect": "laser"}}]}, "sections": {"drop": ["Gold"]}}', 'Gern!\n{"cues": {"Gold": [{"group": "mover", "movement": {"effect": "circle"}}]}, "sections": {"drop": ["Gold"]}, "palettes": {"Edel": ["#ffaa00", "#ffffff", "#ff5500"]}}']
    fragen = []

    async def ki(call):
        fragen.append(call.data)
        return {"data": antworten[len(fragen) - 1]}

    hass.services.async_register("ai_task", "generate_data", ki, supports_response=SupportsResponse.ONLY)
    await richte_ein(hass, geraet)
    await hass.services.async_call(DOMAIN, "create_show", {"name": "Silvester", "description": "Gold", "ai_task": "ai_task.ollama"}, blocking=True)
    assert len(fragen) == 2 and "Unbekannte Bewegung" in fragen[1]["instructions"] and fragen[0]["entity_id"] == "ai_task.ollama"
    assert geraet.shows["Silvester"]["sections"]["drop"] == ["Gold"]
    await asyncio.sleep(0.6)
    assert "Silvester" in hass.states.get(eid(hass, "select", "show_file")).attributes["options"]


RATE, FMT = 48_000, AudioFormat(sample_rate=48_000, bit_depth=16, channels=2)


def kick(sekunden):
    aus = bytearray()
    for n in range(int(RATE * sekunden)):
        p = (n / RATE) % 0.5
        aus += struct.pack("<h", int(math.exp(-p * 12) * math.sin(2 * math.pi * 60 * p) * 27000)) * 2
    return bytes(aus)


@pytest.fixture
async def server(socket_enabled, monkeypatch):
    s = SendspinServer(loop=asyncio.get_running_loop(), identity=Identity.generate(), server_name="Music Assistant", pairing_store=InMemoryServerPairingStore())
    app = web.Application()
    app.router.add_get(SendspinServer.API_PATH, s.on_client_connect)
    t = TestServer(app, host="127.0.0.1")
    await t.start_server()
    monkeypatch.setattr("custom_components.leskalight.zentrale.SENDSPIN_PORT", t.port)
    yield s
    await t.close()
    await s.close()


async def test_musik_von_music_assistant(hass, geraet, server):
    """Echter Sendspin-Server: Freigabe, Schläge, Farben. Die Schläge müssen auf der Geräteuhr stimmen."""
    e = await richte_ein(hass, geraet, sendspin_host="127.0.0.1")
    z = e.runtime_data
    status = eid(hass, "sensor", "ma_status")
    await bis(lambda: hass.states.get(status).state == "wartet_auf_freigabe")
    await freigeben(server, z.verbindung.client_id)
    await bis(lambda: hass.states.get(status).state == "verbunden")
    gruppe = server.get_client(z.verbindung.client_id).group
    strom = gruppe.start_stream()
    gruppe.group_role("color").set_color(Color(primary=(220, 30, 60), accent=(30, 200, 220)))
    pcm, schritt, beats = kick(9), RATE // 10 * 4, []
    for o in range(0, len(pcm), schritt):
        strom.prepare_audio(pcm[o : o + schritt], FMT)
        start = await strom.commit_audio()
        if not beats:
            beats = [start + k * 500_000 for k in range(18)]
            gruppe.group_role("visualizer").append_beat_schedule([BeatTiming(ts, k % 4 == 0) for k, ts in enumerate(beats)])
        await strom.sleep_to_limit_buffer(1_500_000)
    await asyncio.sleep(1)
    spiel = [(t, d) for t, d in geraet.pakete if d["play"]]
    assert len(spiel) > 20
    from time import monotonic

    # Soll: Serverzeit -> eigene Uhr -> Geräteuhr
    soll = [(monotonic() * 1e6 + z.verbindung.eigene_zeit(b)) / 1000 + geraet.versatz for b in beats]
    abw, voraus = [], []
    for t, d in spiel[8:]:
        nrs = [n for _, n in d["beats"]]
        assert nrs == sorted(set(nrs))
        for ms, n in d["beats"]:
            i = min(range(len(soll)), key=lambda k: abs(soll[k] - ms))
            abw.append(abs(soll[i] - ms))
            assert (n % 4 == 0) == (i % 4 == 0)
        if d["beats"]:
            voraus.append(d["beats"][-1][0] - t)
    print("Abweichung ms: max", max(abw), "Vorlauf ms: median", sorted(voraus)[len(voraus) // 2], "bpm", spiel[-1][1]["bpm"], "Bild", spiel[-1][1]["frames"][-1])
    assert max(abw) < 12
    assert abs(spiel[-1][1]["bpm"] - 120) < 0.5
    assert max(b[3] for _, d in spiel for b in d["frames"]) > 0.6  # Bass erkannt
    gruppe.stop_stream()
    # Pause: ganz ruhiges Licht (Musikteil "silence"), bei „Musik von: Aus“ nicht
    await bis(lambda: (f := geraet.pakete[-1][1].get("frames")) and len(f) == 1 and f[0][1:] == [0, 0, 0, 0])
    z.merk["folgen"] = "aus"
    await bis(lambda: geraet.pakete[-1][1]["play"] == 0)
    from custom_components.leskalight.diagnostics import async_get_config_entry_diagnostics

    d = await async_get_config_entry_diagnostics(hass, e)
    assert len(d["spektrum"]) > 100 and "identity" not in str(d)
    assert await hass.config_entries.async_unload(e.entry_id)


async def test_takt_ohne_smart_fades(hass, geraet, server):
    """Echter Sendspin-Server ohne Schläge: Die Integration findet den Takt im Spektrum."""
    from time import monotonic

    e = await richte_ein(hass, geraet, sendspin_host="127.0.0.1")
    z = e.runtime_data
    await bis(lambda: z.verbindung.zustand != "getrennt")
    await freigeben(server, z.verbindung.client_id)
    await bis(lambda: z.verbindung.zustand == "verbunden")
    strom = server.get_client(z.verbindung.client_id).group.start_stream()
    pcm, schritt, anfang = kick(12), RATE // 10 * 4, None
    for o in range(0, len(pcm), schritt):
        strom.prepare_audio(pcm[o : o + schritt], FMT)
        start = await strom.commit_audio()
        anfang = anfang or start
        await strom.sleep_to_limit_buffer(1_500_000)
    d = next(d for _, d in reversed(geraet.pakete) if d["play"] and d["beats"])
    null = (monotonic() * 1e6 + z.verbindung.eigene_zeit(anfang)) / 1000 + geraet.versatz
    abw = [(ms - null) / 500 for ms, _ in d["beats"]]
    print("Abweichung ms", [round((a - round(a)) * 500) for a in abw])
    assert abs(d["bpm"] - 120) < 1.5 and max(abs(a - round(a)) * 500 for a in abw) < 75  # aiosendspin 10 datiert die Bilder etwa 45 ms später als Version 14, die Music Assistant benutzt
    assert await hass.config_entries.async_unload(e.entry_id)


class Liste(list):
    def get(self, i):
        return next((p for p in self if p.player_id == i), None)


async def test_folgen_titel_songtext(hass, geraet, server, monkeypatch):
    """Nachgebaute Music-Assistant-Integration: dem spielenden Player folgen, Titel, Farben, Szenen, Titelstil."""
    e = await richte_ein(hass, geraet, sendspin_host="127.0.0.1")
    z = e.runtime_data
    await bis(lambda: z.verbindung.zustand != "getrennt")
    await freigeben(server, z.verbindung.client_id)
    await bis(lambda: z.verbindung.zustand == "verbunden")
    import time

    def spieler(i, name, **mehr):
        return SimpleNamespace(player_id=i, name=name, available=True, enabled=True, type="player", playback_state="idle", synced_to=None, active_group=None, group_members=[], current_media=None, elapsed_time=None, elapsed_time_last_updated=None) if not mehr else SimpleNamespace(**(spieler(i, name).__dict__ | mehr))

    media = SimpleNamespace(title="Wildfire", artist="Band", uri="library://track/1", source_id="q", palette=SimpleNamespace(primary=(200, 40, 40), accent=(40, 40, 200), background_dark=None), elapsed_time=19.0, elapsed_time_last_updated=time.time())
    fernseher = spieler("tv", "Giebel", playback_state="playing", current_media=SimpleNamespace(**(media.__dict__ | {"title": "TV", "source_id": "TV"})))
    kueche, wohnen, ich = spieler("k", "Küche"), spieler("w", "Wohnzimmer", playback_state="playing", current_media=media), spieler(z.verbindung.client_id, "LeskaLight", type="light")
    gruppen = []

    class Players(Liste):
        async def group(self, a, b):
            gruppen.append((a, b))
            if len(gruppen) == 1:
                raise RuntimeError("Players cannot be grouped")
            ich.synced_to = b

    async def text(_):
        return None, "[00:20.00]we are on fire\n"

    mass = SimpleNamespace(players=Players([fernseher, kueche, wohnen, ich]), player_queues=SimpleNamespace(get=lambda i: SimpleNamespace(current_item=SimpleNamespace(media_item="t")) if i == "q" else None), metadata=SimpleNamespace(get_track_lyrics=text))
    monkeypatch.setattr(type(z), "mass", property(lambda s: mass))
    await bis(lambda: any("track" in b for b in geraet.befehle))
    assert z.folgt == "w" and gruppen[0] == (z.verbindung.client_id, "w")
    assert next(b for b in geraet.befehle if "track" in b)["track"]["title"] == "Wildfire"
    status = eid(hass, "sensor", "ma_status")
    assert hass.states.get(status).state == "nicht_gruppiert" and "cannot be grouped" in hass.states.get(status).attributes["fehler"]
    await bis(lambda: any(b.get("scene") == "Feuer" for b in geraet.befehle))  # ohne Gruppe kommt die Szene über HTTP
    z._nicht_vor = 0
    await bis(lambda: ich.synced_to == "w" and z.gruppenfehler is None)
    # Titelstil merken, Titel wechseln, zurück
    await hass.services.async_call("select", "select_option", {"entity_id": eid(hass, "select", "palette"), "option": "Feuer"}, blocking=True)
    await asyncio.sleep(0.6)
    await hass.services.async_call("button", "press", {"entity_id": eid(hass, "button", "remember_track")}, blocking=True)
    await hass.services.async_call("select", "select_option", {"entity_id": eid(hass, "select", "palette"), "option": "Automatisch"}, blocking=True)
    await asyncio.sleep(0.6)
    wohnen.current_media = SimpleNamespace(**(media.__dict__ | {"title": "Anderes"}))
    await bis(lambda: z.titel["title"] == "Anderes")
    assert geraet.set["palette"] == ""
    wohnen.current_media = media
    await bis(lambda: geraet.set["palette"] == "Feuer")
    wohnen.current_media = SimpleNamespace(**(media.__dict__ | {"title": "Anderes"}))
    await bis(lambda: geraet.set["palette"] == "")
    await hass.services.async_call("button", "press", {"entity_id": eid(hass, "button", "forget_track")}, blocking=True)
    # Fester Player und Aus
    await hass.services.async_call("select", "select_option", {"entity_id": eid(hass, "select", "follow"), "option": "Küche"}, blocking=True)
    await bis(lambda: z.folgt == "k")
    assert await hass.config_entries.async_unload(e.entry_id)


async def test_titelstil_ohne_titel(hass, geraet):
    await richte_ein(hass, geraet)
    with pytest.raises(HomeAssistantError):
        await hass.services.async_call("button", "press", {"entity_id": eid(hass, "button", "remember_track")}, blocking=True)


async def test_nach_updates_suchen(hass, geraet, monkeypatch):
    from custom_components.leskalight import zentrale
    from homeassistant.components import persistent_notification

    await richte_ein(hass, geraet)
    texte, gesucht = [], []
    monkeypatch.setattr(persistent_notification, "async_create", lambda h, t, *a: texte.append(t))

    async def druecke():
        await hass.services.async_call("button", "press", {"entity_id": eid(hass, "button", "firmware_check")}, blocking=True)
        return texte[-1]

    monkeypatch.setattr(zentrale, "_lies_firmware", lambda: None)
    assert "nicht gefunden" in await druecke()

    async def refresh(_):
        gesucht.append(1)
        hass.states.async_set("update.paket", "on", {"domain": "leskalight", "repository": "a/b", "latest_version": "v9", "error": None})

    hass.services.async_register("best_store", "refresh", refresh)
    assert "Im Best Store gibt es v9" in await druecke() and gesucht
    monkeypatch.setattr(zentrale, "_lies_firmware", lambda: {"version": "0.9.9", "build": 999})
    assert "Version 0.9.9 liegt bereit" in await druecke()
    assert hass.states.get(eid(hass, "update", "firmware")).attributes["latest_version"] == "0.9.9"
    monkeypatch.setattr(zentrale, "_lies_firmware", lambda: None)
    hass.states.async_set("update.paket", "off", {"domain": "leskalight", "repository": "a/b", "error": None})
    hass.services.async_register("best_store", "refresh", lambda c: None)
    assert "Alles aktuell" in await druecke()


def test_buehne_aktuell():
    """Die 3D-Ansicht fürs Lichtpult stammt aus der Oberfläche des Geräts: tools/buehne.py ausführen, wenn das hier fehlschlägt."""
    import importlib.util
    from pathlib import Path

    s = importlib.util.spec_from_file_location("buehne", Path(__file__).parent.parent / "tools/buehne.py")
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    assert m.ZIEL.read_text(encoding="utf-8") == m.baue()


async def test_lichtpult(hass, geraet, hass_ws_client, monkeypatch):
    """Befehle fürs Lichtpult: Stand, Licht, Musik, Songtext."""

    e = await richte_ein(hass, geraet)
    z = e.runtime_data
    ws = await hass_ws_client(hass)

    async def frage(**d):
        await ws.send_json_auto_id(d)
        return await ws.receive_json()

    r = (await frage(type="leskalight/live", all=True))["result"]
    assert r["music"] is None and r["rig"]["fixtures"] and r["show"]["cues"] and "out" in r["live"]
    assert (await frage(type="leskalight/send", data={"bump": "flash", "hold": 400}))["success"]
    assert {"bump": "flash", "hold": 400} in geraet.befehle
    assert not (await frage(type="leskalight/music", action="next"))["success"]

    laut, wege = [], []
    media = SimpleNamespace(title="A", artist="B", image_url="http://x/y.jpg", duration=200, source_id="q")

    def ton(i, v):
        return SimpleNamespace(player_id=i, name=i, playback_state="playing", volume_level=v, group_members=["w", "k", "licht"], current_media=media)

    alle = Liste([ton("w", 40), ton("k", 20), SimpleNamespace(player_id="licht", volume_level=None)])

    class Players(Liste):
        async def volume_set(self, i, v):
            self.get(i).volume_level = v
            laut.append((i, v))

    class Schlangen:
        s = SimpleNamespace(queue_id="q", next_item=SimpleNamespace(name="C - D"), crossfade_enabled=False, corrected_elapsed_time=12.0, current_item=None)

        def get(self, i):
            return self.s if i == "q" else None

        async def next(self, q):
            wege.append((q, max(p.volume_level for p in alle[:2])))
            media.title = "Neu"

        async def crossfade(self, q, an):
            self.s.crossfade_enabled = an

    mass = SimpleNamespace(players=Players(alle), player_queues=Schlangen())
    monkeypatch.setattr(type(z), "mass", property(lambda s: mass))
    z.folgt = "w"
    z.liedtext = {"key": 7, "lines": [(1000, "Zeile")], "plain": None}
    m = (await frage(type="leskalight/live"))["result"]["music"]
    assert m["title"] == "A" and m["next"] == "C - D" and m["volume"] == 30 and m["elapsed"] == 12 and m["karaoke"] == "sync"
    assert (await frage(type="leskalight/lyrics"))["result"]["lines"] == [[1000, "Zeile"]]
    assert (await frage(type="leskalight/music", action="next"))["success"] and wege == [("q", 40)] and not laut
    assert (await frage(type="leskalight/music", action="volume", value=60))["success"] and laut[-2:] == [("w", 80), ("k", 40)]
    assert (await frage(type="leskalight/music", action="crossfade", value=True))["success"] and Schlangen.s.crossfade_enabled


async def test_fernseher(hass, geraet, hass_ws_client, hass_client_no_auth):
    """Fernseher koppeln, einstellen, mit Musikdaten versorgen und über Home Assistant starten."""
    from homeassistant.helpers import entity_registry as er
    from pytest_homeassistant_custom_component.common import MockConfigEntry, async_mock_service

    from custom_components.leskalight.sendezeit import jetzt_us

    e = await richte_ein(hass, geraet)
    z = e.runtime_data
    ws, tv = await hass_ws_client(hass), await hass_client_no_auth()
    # Die Seiten gibt es nur mit Oberfläche, hier von Hand anmelden
    from custom_components.leskalight import panel
    from custom_components.leskalight.tv import Daten, Seite

    if not any(getattr(r, "canonical", "") == "/leskatv/daten" for r in hass.http.app.router.resources()):
        hass.http.app._router._frozen = False
        hass.http.register_view(Seite("/x"))
        hass.http.register_view(Daten("/x", panel._zentrale_oder_nichts))

    async def frage(**d):
        await ws.send_json_auto_id({"type": "leskalight/tv"} | d)
        return await ws.receive_json()

    kopf = {"X-TV": "a" * 32}
    assert "leskatv" in await (await tv.get("/leskatv")).text()
    assert (await tv.get("/leskatv/daten")).status == 403
    r = await (await tv.get("/leskatv/daten", headers=kopf)).json()
    assert len(r["code"]) == 4 and "music" not in r
    s = (await frage())["result"]
    assert s["waiting"] == [r["code"]] and not s["control"] and not s["paired"]
    assert not (await frage(allow="0000"))["success"] and not (await frage(set={"visual": "quatsch"}))["success"]
    assert not (await frage(run=True))["success"]
    assert (await frage(allow=r["code"]))["result"]["paired"] == 1
    assert (await frage(set={"inhalt": "karaoke"}))["result"]["set"].items() >= {"inhalt": "karaoke", "visual": "wechsel", "staerke": 75}.items()
    assert (await frage(set={"staerke": 40, "farben": "bunt"}))["result"]["set"]["staerke"] == 40 and not (await frage(set={"staerke": 400}))["success"]

    assert (await frage(set={"schluss_gross": "Prosit 2027!", "schluss_dauer": 8}))["result"]["set"]["schluss_dauer"] == 8
    assert not (await frage(set={"schluss_gross": "x" * 61}))["success"] and (await frage(preview=True))["success"] and z.tv.probe == 1
    assert (await frage(set={"inhalt": "uhr", "uhr": True, "mitternacht": 10}))["result"]["set"]["mitternacht"] == 10 and not (await frage(set={"mitternacht": 7}))["success"]
    for gut in ({"moment_datum": "2027-05-03", "moment_zeit": "18:30", "moment_text": "Alles Gute!", "moment_nachher": 15}, {"moment_datum": ""}):
        assert (await frage(set=gut))["result"]["set"].items() >= gut.items()
    for schlecht in ({"moment_datum": "3.5.2027"}, {"moment_zeit": "25:00"}, {"moment_text": "x" * 61}):
        assert not (await frage(set=schlecht))["success"]
    assert (await frage(preview_clock=True))["success"]
    assert not z.tv.kurz()["online"] and "code" not in await (await tv.get("/leskatv/daten", headers=kopf)).json()
    for was, soll in (("uhr", "uhr"), ("text", "text"), ("text", "")):  # wechseln, noch einmal blendet aus
        assert (await frage(show=was))["success"] and z.tv.kurz() == {"online": True, "zeig": soll}
        assert (await (await tv.get("/leskatv/daten", headers=kopf)).json())["zeig"] == soll
    r = await (await tv.get("/leskatv/daten", headers=kopf)).json()
    ort = dt_util.now().replace(tzinfo=dt_util.UTC).timestamp() * 1000
    assert r["probe_uhr"] == 1 and abs(r["now"] + r["wall"] - ort) < 3000

    j = jetzt_us()
    z.plan.mitschnitt.extend([(j - 5_000_000, [0] * 16), (j + 500_000, [65535] * 16), (j + 900_000, [0] * 16), (j + 9_000_000, [0] * 16)])
    z.liedtext = {"key": 4, "lines": [(1000, "Zeile")], "plain": None}
    r = await (await tv.get("/leskatv/daten", headers=kopf)).json()
    assert [b[1] for b in r["spectrum"]] == ["ff" * 16, "00" * 16] and r["lyrics"]["lines"] == [[1000, "Zeile"]] and "beat" in r
    r = await (await tv.get(f"/leskatv/daten?text=4&strom={r['stream']}&seit={r['spectrum'][0][0]}", headers=kopf)).json()
    assert "lyrics" not in r and all(b[1] == "00" * 16 for b in r["spectrum"])
    z.strom_leeren()
    r2 = await (await tv.get("/leskatv/daten", headers=kopf)).json()
    assert not r2["spectrum"] and r2["stream"] == r["stream"] + 1

    lg = MockConfigEntry(domain="webostv", data={"host": "192.168.1.9"})
    lg.add_to_hass(hass)
    ent = er.async_get(hass).async_get_or_create("media_player", "webostv", "x", config_entry=lg).entity_id
    hass.states.async_set(ent, "on")
    befehle, tasten = async_mock_service(hass, "webostv", "command"), async_mock_service(hass, "webostv", "button")
    assert (await frage(run=True))["result"]["starting"]
    for _ in range(50):
        await asyncio.sleep(0.05)
        if befehle:
            break
    ziel = befehle[0].data
    assert ziel["entity_id"] == ent and ziel["command"] == "system.launcher/open" and "/leskatv#" in ziel["payload"]["target"]
    r = await (await tv.get("/leskatv/daten", headers={"X-TV": ziel["payload"]["target"].split("#")[1]})).json()
    assert "code" not in r and "music" in r
    for _ in range(80):
        await asyncio.sleep(0.05)
        if tasten:
            break
    assert tasten[0].data["button"] == "ENTER"
    assert (await frage(run=False))["success"] and befehle[1].data["payload"] == {"id": "com.webos.app.browser"}
    assert (await frage(forget=True))["result"]["paired"] == 0
    assert "code" in await (await tv.get("/leskatv/daten", headers=kopf)).json()


async def test_raumlicht(hass, geraet, hass_ws_client, monkeypatch):
    """Zimmerlampen folgen den Looks langsam, werden beim Blackout dunkel und danach wieder wie vorher."""
    from pytest_homeassistant_custom_component.common import async_mock_service

    from custom_components.leskalight import raumlicht as rl

    monkeypatch.setattr(rl, "PAUSE", 0)
    monkeypatch.setattr(rl, "ABSTAND", 0.8)
    farbe = {"supported_color_modes": ["color_temp", "xy"], "supported_features": 32}
    hass.states.async_set("light.a", "on", farbe | {"brightness": 90, "color_mode": "color_temp", "color_temp_kelvin": 2700})
    hass.states.async_set("light.b", "off", farbe)
    hass.states.async_set("light.weg", "unavailable", farbe)
    e = await richte_ein(hass, geraet)
    an, aus = async_mock_service(hass, "light", "turn_on"), async_mock_service(hass, "light", "turn_off")
    assert not rl._farbig(hass.states.get("light.a"), "matter") and rl._farbig(hass.states.get("light.a"), "hue")
    z = e.runtime_data
    live = {"mode": "auto", "cue": "Welle", "pal": "P", "part": "groove", "album": False, "blackout": False, "set": {"master": 1}}
    monkeypatch.setattr(type(z), "frischester_stand", lambda s: dict(live))
    z.show = z.show | {"palettes": [{"name": "P", "colors": ["#ff0000", "#0000ff", "#ffffff"]}]}
    ws = await hass_ws_client(hass)

    async def frage(**d):
        await ws.send_json_auto_id({"type": "leskalight/room"} | d)
        return await ws.receive_json()

    r = (await frage())["result"]
    assert {x["id"] for x in r["lights"]} == {"light.a", "light.b"} and not r["set"]["an"] and not an
    assert not (await frage(set={"lampen": ["switch.x"]}))["success"]
    await frage(set={"lampen": ["light.a", "light.b", "light.weg"], "helligkeit": 50, "an": True})
    await asyncio.sleep(0.3)
    assert [c.data["entity_id"] for c in an] == ["light.a", "light.b"]
    assert {tuple(c.data["rgb_color"]) for c in an} == {(255, 0, 0), (0, 0, 255)} and an[0].data["brightness_pct"] == 40 and an[0].data["transition"] == 2.5
    # Neuer Look: erst nach dem Mindestabstand, auch wenn er sich mehrfach ändert
    for name in ("Kreise", "Cancan", "Schwenk"):
        live["cue"] = name
        await asyncio.sleep(0.1)
    assert len(an) == 2
    await asyncio.sleep(1.4)
    assert len(an) == 4
    live["blackout"] = True
    await asyncio.sleep(0.7)
    assert [c.data["entity_id"] for c in aus] == ["light.a", "light.b"]
    live["blackout"] = False
    await asyncio.sleep(0.7)
    assert len(an) == 6
    live["mode"] = "off"
    await asyncio.sleep(0.7)
    assert an[-1].data == {"entity_id": "light.a", "brightness": 90, "color_temp_kelvin": 2700} and aus[-1].data == {"entity_id": "light.b"}
    assert not z.merk["raum_vorher"]


async def test_wuensche(hass, geraet, hass_ws_client, monkeypatch):
    """Wünsche stehen hinter den anderen Wünschen und vor der Playlist, Umsortieren und Löschen, nie versehentlich ersetzen."""
    e = await richte_ein(hass, geraet)
    z = e.runtime_data

    def titel(n, wer="Band", **k):
        a = SimpleNamespace(name=wer, uri=f"s://artist/{wer}")
        return SimpleNamespace(**({"uri": f"s://track/{n}", "media_type": "track", "name": n, "version": "", "artists": [a], "album": None, "duration": 200, "available": True} | k))

    class Schlangen:
        """So verhält sich Music Assistant: „next“ fügt nach dem geladenen Titel ein, verschoben wird erst herausnehmen, dann einsetzen."""

        def __init__(self):
            self.t = [self.q(f"P{i}") for i in range(300)]
            self.s = SimpleNamespace(queue_id="q", current_index=80, index_in_buffer=81, ended=False, display_name="Wohnzimmer", state="playing", corrected_elapsed_time=20.0)
            self.art = []

        def q(self, n):
            self.nr = getattr(self, "nr", 0) + 1
            return SimpleNamespace(queue_item_id=f"i{self.nr}", name=n, duration=200, media_item=titel(n))

        def get(self, i):
            self.s.items = len(self.t)
            return self.s

        async def get_queue_items(self, q, limit, offset):
            return self.t[offset : offset + limit]

        async def play_media(self, q, uri, option):
            self.art.append(option)
            i = self.s.index_in_buffer + 1
            self.t[i:i] = [self.q(n) for n in ([f"M{k}" for k in range(900)] if uri.endswith("/lang") else uri.split("/")[-1].split("+"))]

        async def move_item(self, q, kennung, um):
            i = next(k for k, x in enumerate(self.t) if x.queue_item_id == kennung)
            assert um and i + um > self.s.index_in_buffer and i + um <= len(self.t)
            x = self.t.pop(i)
            self.t.insert(i + um, x)

        async def delete_item(self, q, kennung):
            self.t = [x for x in self.t if x.queue_item_id != kennung]

    class Musik:
        async def get_item_by_uri(self, uri):
            return SimpleNamespace(uri=uri, item_id="lang", provider="s", media_type="playlist", name="Monkeymix", owner="ich")

        get_album_tracks = get_artist_tracks = None

        async def get_playlist_tracks(self, kennung, anbieter, limit=500, offset=0):
            return [titel(f"M{i}") for i in range(1234)][offset : offset + limit]

        async def search(self, text, arten, limit, library_only=False):
            return SimpleNamespace(
                tracks=[titel("Atemlos", "Anna", version="Karaoke Version"), titel("Atemlos", "Helene"), titel("Atemlos", "Helene", uri="s://track/2"), titel("Weg", available=False)],
                artists=[], albums=[], playlists=[],
            )

    schl = Schlangen()
    p = SimpleNamespace(player_id="w", name="w", current_media=SimpleNamespace(source_id="q"), group_members=[], playback_state="playing")
    mass = SimpleNamespace(players=Liste([p]), player_queues=schl, music=Musik())
    monkeypatch.setattr(type(z), "mass", property(lambda s: mass))
    z.folgt = "w"
    ws = await hass_ws_client(hass)

    async def frage(typ, **d):
        await ws.send_json_auto_id({"type": f"leskalight/{typ}"} | d)
        r = await ws.receive_json()
        return r["result"] if r["success"] else r["error"]["message"]

    def kommt(n=8):
        return [x.name for x in schl.t[81 : 81 + n]]

    r = await frage("search", text="atemlos")
    assert [(t["title"], t["artist"]) for t in r["tracks"]] == [("Atemlos", "Helene"), ("Atemlos", "Anna")]
    for n in ("A", "B", "C"):
        r = await frage("queue_do", action="add", uri=f"s://track/{n}")
    assert kommt() == ["P81", "A", "B", "C", "P82", "P83", "P84", "P85"] and schl.art == ["next"] * 3 and len(r["ids"]) == 1
    await frage("queue_do", action="add", uri="s://track/N", where="next")
    await frage("queue_do", action="add", uri="s://track/D")
    assert kommt() == ["P81", "N", "A", "B", "C", "D", "P82", "P83"]
    await frage("queue_do", action="add", uri="s://album/X+Y+Z")
    assert kommt(10) == ["P81", "N", "A", "B", "C", "D", "X", "Y", "Z", "P82"]
    # Eine ganze Playlist gilt nicht als Wunsch: Einzelne Lieder kommen davor, Zurücknehmen geht am Stück
    r = await frage("queue_do", action="add", uri="s://playlist/" + "+".join(f"L{i}" for i in range(20)))
    assert kommt(8) == ["P81", "N", "A", "B", "C", "D", "L0", "L1"] and len(r["ids"]) == 20
    r2 = await frage("queue_do", action="add", uri="s://track/S")
    assert kommt(8) == ["P81", "N", "A", "B", "C", "D", "S", "L0"]
    await frage("queue_do", action="remove", items=r["ids"])
    await frage("queue_do", action="remove", item=r2["ids"][0])
    # Lange Playlists: alle Titel anzeigen, Wünsche bleiben davor, Zurücknehmen nimmt alles heraus
    r = await frage("browse", uri="s://playlist/lang")
    assert isinstance(r, dict), r
    assert [len(r["tracks"]), r["tracks"][-1]["title"]] == [1234, "M1233"]
    vorher = [x.name for x in schl.t]
    r = await frage("queue_do", action="add", uri="s://playlist/lang")
    assert kommt(8) == ["P81", "N", "A", "B", "C", "D", "M0", "M1"] and len(r["ids"]) == 900
    await frage("queue_do", action="remove", items=r["ids"])
    assert [x.name for x in schl.t] == vorher
    l = await frage("queue")
    assert [x["title"] for x in l["next"][:3]] == ["P81", "N", "A"] and l["current"]["title"] == "P80" and l["played"][-1]["title"] == "P79"
    schl.s.current_item, schl.s.next_item, schl.s.crossfade_enabled = schl.t[80], SimpleNamespace(name="veraltet"), False
    assert z.musik.stand()["next"] == "P81"
    assert not l["next"][6]["wish"] and l["next"][0]["locked"] and not l["next"][1]["locked"] and l["next"][1]["wish"] and not l["next"][9]["wish"]
    assert len(l["next"]) + len(l["played"]) + 1 + l["more"] <= len(schl.t)
    ids = {x["title"]: x["id"] for x in l["next"]}
    await frage("queue_do", action="move", item=ids["D"], after=ids["N"])
    await frage("queue_do", action="move", item=ids["N"], after=ids["Z"])
    assert kommt(10) == ["P81", "D", "A", "B", "C", "X", "Y", "Z", "N", "P82"]
    await frage("queue_do", action="move", item=ids["P90"], after=None)
    assert kommt(3) == ["P81", "P90", "D"] and ids["P90"] in z.wuensche._ids
    await frage("queue_do", action="remove", item=ids["P90"])
    # Ein weit nach hinten gezogener Wunsch zieht die nächsten nicht mit
    await frage("queue_do", action="move", item=ids["N"], after=ids["P95"])
    await frage("queue_do", action="add", uri="s://track/E")
    assert kommt(9) == ["P81", "D", "A", "B", "C", "E", "X", "Y", "Z"]
    assert "schon dran" in await frage("queue_do", action="move", item=ids["P81"], after=ids["A"])
    assert "nicht mehr" in await frage("queue_do", action="remove", item="weg")
    assert schl.art.count("replace") == 0 and schl.art.count("play") == 0


def test_musikbefehle():
    """Jeder Musikbefehl der Oberfläche muss auch angenommen werden."""
    import re
    from pathlib import Path

    ordner = Path(__file__).parent.parent / "custom_components" / "leskalight"
    erlaubt = set(re.findall(r'"(\w+)"', re.search(r'"action"\): vol\.In\(\[("next"[^\]]*)', (ordner / "panel.py").read_text()).group(1)))
    benutzt = {b for d in ("pult.js", "musik.js") for b in re.findall(r"spiele\('(\w+)'", (ordner / "frontend" / d).read_text())}
    assert {"next", "play_pause"} <= benutzt <= erlaubt
