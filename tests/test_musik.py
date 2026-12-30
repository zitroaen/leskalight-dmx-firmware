import math

from custom_components.leskalight.ki import lies_antwort, verbinde_mit_basis
from custom_components.leskalight.musik import AUFBAU, DROP, GROOVE, RUHIG, STILLE, Fahrplan, einwuerfe, lichtfarben


def _wert(amp):
    return 0 if amp <= 0.001 else round((20 * math.log10(amp) + 60) / 60 * 65535)


def test_schlagnummern():
    p = Fahrplan()
    for i in range(20):
        p.schlag(1_000_000 + i * 500_000, i % 4 == 2)
    nr = dict(p.schlaege)
    assert all(nr[1_000_000 + i * 500_000] % 4 == 0 for i in range(2, 20, 4))
    assert round(p.bpm) == 120
    alt = p.nummer
    p.schlag(1_000_000 + 21 * 500_000, False)  # ein Schlag fehlte
    assert p.nummer == alt + 2
    p.leere()
    p.schlag(30_000_000, False)
    assert p.schlaege[0][1] == alt + 3
    # Neuer Titel, dessen Taktanfang versetzt liegt, und ein Walzer
    p = Fahrplan()
    for i in range(24):
        p.schlag(1_000_000 + i * 500_000, (i < 8 and i % 4 == 0) or (i >= 9 and i % 4 == 1))
    assert p.schlaege[-3][1] % 4 == 0
    p = Fahrplan()
    for i in range(30):
        p.schlag(1_000_000 + i * 500_000, i % 3 == 0)
    assert p.nummer <= 34


def test_musikteile():
    p = Fahrplan()
    teile = {}
    for i in range(20 * 70):
        t = i / 20
        ph = (t * 2) % 1
        bass = 0 if 24 <= t < 36 or t > 60 else 0.6 * math.exp(-4 * ph)
        rest = 0 if t > 60 else 0.12 + 0.1 * math.exp(-6 * ph)
        if i % 10 == 0:
            p.schlag(int(t * 1e6) + 1, i % 40 == 0)
        werte = [_wert(bass)] * 2 + [_wert(rest / 3)] * 14
        p.lautheit(_wert(bass + rest))
        p.spektrum(int(t * 1e6) + 1, werte)
        teile[round(t, 2)] = p.bilder[-1].teil
    assert teile[20] == GROOVE
    assert teile[32] in (RUHIG, AUFBAU)
    assert teile[36.4] == DROP and teile[35.9] != DROP
    assert teile[68] == STILLE
    s, b = p.ausschnitt(20_000_000)
    assert s[0][0] >= 19_000_000 and b[0].zeit <= 20_000_000 < b[1].zeit and len(s) == 18


def test_farben():
    assert lichtfarben([(120, 120, 120), (10, 10, 12)]) is None
    f = lichtfarben([(180, 40, 40), (40, 60, 150), None])
    assert f[0].startswith("#ff") and len(f) == 3 and f[1].endswith("ff")
    assert len(lichtfarben([(200, 30, 30)])) == 3


def test_songtexte():
    woerter = [["fire", "Feuer", 8], ["thunder", "Gewitter", 4], ["put your hands", "Hände hoch", 8]]
    lrc = "[ti:x]\n[00:10.50]Some fire here\n[00:20.00]We burn like fire tonight\n[01:20.00]We burn like fire tonight\n[01:55.25]Put your  hands up\n[02:00.00]firefighter\n[03:00.5][04:00.00]Thunder!\n"
    assert einwuerfe(lrc, woerter) == [(20000, "Feuer", 8), (80000, "Feuer", 8), (115250, "Hände hoch", 8), (180500, "Gewitter", 4), (240000, "Gewitter", 4)]
    assert einwuerfe("kein Zeitstempel fire", woerter) == []


def test_ki_antwort():
    assert lies_antwort('<think>{"x"</think>Hier:\n```json\n{"a": 1}\n```') == {"a": 1}
    basis = {"sections": {k: ["A"] for k in ("silence", "calm", "groove", "build", "drop")}, "cues": {"A": [{}], "F": [{}], "Z": [{}]}, "bumps": {"f": {"cue": "F"}}, "palettes": {"P": []}}
    s = verbinde_mit_basis(basis, {"cues": {"N": [{}], "U": [{}]}, "sections": {"drop": ["N", "fehlt"]}}, "Neu")
    assert s["sections"]["drop"] == ["N"] and s["sections"]["calm"] == ["A"] and set(s["cues"]) == {"A", "F", "N"} and s["name"] == "Neu"
