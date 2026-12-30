"""Auftrag an die KI und Prüfung ihrer Antwort. Die KI beschreibt nur Cues und Farben, nie DMX-Werte."""

from __future__ import annotations

import json
import re
from typing import Any

TEILE = ("calm", "groove", "build", "drop")

ANLEITUNG = """Du entwirfst eine Lichtshow. Wunsch: {beschreibung}
Vorhandene Lampenrollen: {rollen}.

Antworte nur mit einem JSON-Objekt, ohne Erklärung:
{{"palettes": {{"Name": ["#hauptfarbe", "#akzent", "#hintergrund"]}},
 "cues": {{"Name": [RECIPE, RECIPE]}},
 "sections": {{"calm": ["Name"], "groove": ["Name", "Name"], "build": ["Name"], "drop": ["Name", "Name"]}}}}

Liefere 3 bis 5 Paletten mit kräftigen Farben und 6 bis 10 Cues. Jeder Cue hat ein Recipe für "mover" und eines für "all".
RECIPE = {{"group": "mover", "position": "fan", "open": 0.8, "movement": {{"effect": "wave", "size": 0.5, "rate": 8, "spread": 1, "wings": 2}}, "dimmer": {{"effect": "pulse", "size": 0.5, "rate": 1}}, "color": {{"effect": "split", "use": ["primary", "accent"]}}, "rotation": 0.3}}

Erlaubt:
position: up, fan, cross, converge, floor, ceiling, wall, scatter
movement.effect: none, circle, figure8, pan_sweep, tilt_sweep, wave, cancan, fly_out, ballyhoo
dimmer.effect: static, pulse, chase, build, sparkle, strobe, breathe
color.effect: solid, split, alternate, chase, rainbow, flicker. color.use: primary, accent, background, white
size, spread, rotation, open, intensity: 0 bis 1. rate: Dauer in Schlägen, 1 bis 32. wings: 1 oder 2.
calm ist ruhig und dunkler (rate 16 bis 32), groove im Takt (4 bis 8), build steigert sich, drop ist groß und schnell."""


def lies_antwort(text: Any) -> dict[str, Any]:
    """JSON aus der Antwort holen, auch wenn Text oder Codezeichen darum stehen."""
    if isinstance(text, dict):
        return text
    text = re.sub(r"<think>.*?</think>", "", str(text), flags=re.S)
    a, b = text.find("{"), text.rfind("}")
    if a < 0 or b <= a:
        raise ValueError("Es war kein JSON-Objekt")
    try:
        return json.loads(text[a : b + 1])
    except json.JSONDecodeError as err:
        raise ValueError(f"JSON-Fehler: {err}") from err


def verbinde_mit_basis(basis: dict[str, Any], neu: dict[str, Any], name: str) -> dict[str, Any]:
    """Die neuen Cues bestimmen die Show. Pausen und Songtext-Szenen kommen aus der eingebauten."""
    if not isinstance(neu.get("cues"), dict) or not isinstance(neu.get("sections"), dict):
        raise ValueError("cues oder sections fehlt")
    cues = {str(k)[:31]: v for k, v in neu["cues"].items()}
    teile: dict[str, list[str]] = {"silence": basis["sections"]["silence"]}
    for t in TEILE:
        eigene = [str(c)[:31] for c in neu["sections"].get(t, []) if str(c)[:31] in cues]
        teile[t] = eigene[:16] or basis["sections"][t]
    gebraucht = {c for liste in teile.values() for c in liste} | {b["cue"] for b in basis["bumps"].values()}
    alle = {k: v for k, v in basis["cues"].items() if k in gebraucht} | {k: v for k, v in cues.items() if k in gebraucht}
    paletten = {str(k)[:23]: v for k, v in list((neu.get("palettes") or {}).items())[:16]} or basis["palettes"]
    return {"format": 1, "name": name, "palettes": paletten, "sections": teile, "cues": alle, "bumps": basis["bumps"]}
