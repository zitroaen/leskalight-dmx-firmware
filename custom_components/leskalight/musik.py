"""Aus den Musikdaten von Music Assistant wird ein Fahrplan: Schläge und Musikteile mit Zeitpunkt.

Ohne Home Assistant, damit es sich einzeln testen lässt. Alle Zeiten sind Mikrosekunden der eigenen Uhr.
"""

from __future__ import annotations

import colorsys
import re
from bisect import bisect_left
from collections import deque
from dataclasses import dataclass
from math import exp
from statistics import median

STILLE, RUHIG, GROOVE, AUFBAU, DROP = range(5)
LEISE = 0.01
VOLL = 65535


def _amplitude(wert: int) -> float:
    return 0.0 if wert <= 0 else 10 ** ((wert / VOLL * 60 - 60) / 20)


def _klemme(x: float) -> float:
    return min(1.0, max(0.0, x))


@dataclass(slots=True)
class Bild:
    """Zustand der Musik ab einem Zeitpunkt."""

    zeit: int
    teil: int
    energie: float
    bass: float
    pegel: float


class Fahrplan:
    """Sammelt, was Music Assistant voraus schickt."""

    def __init__(self, bass_bins: int = 2) -> None:
        self._bass_bins = bass_bins
        self.nummer = 0
        self.leere()

    def leere(self) -> None:
        """Vergessen, was noch kommt (Pause oder Sprung). Die Schlagnummern laufen weiter."""
        self.schlaege: deque[tuple[int, int]] = deque(maxlen=600)
        self.bilder: deque[Bild] = deque(maxlen=900)
        self._takt_nr: int | None = None
        self._abstaende: deque[int] = deque(maxlen=9)
        self._vorher: int | None = None
        self._laut_jetzt = 0.0
        self._bass_lang = self._laut_lang = self._dichte_lang = LEISE
        self._bass_kurz = self._laut_kurz = self._dichte = 0.0
        self._energie = 0.4
        self._alt = 0.0
        self._still = 0.0
        self._teil = RUHIG
        self._teil_seit = 0
        self._weg_seit: int | None = None
        self._da_seit: int | None = None

    @property
    def bpm(self) -> float:
        """Tempo der letzten Schläge."""
        return 60e6 / median(self._abstaende) if self._abstaende else 120.0

    def schlag(self, zeit: int, taktanfang: bool) -> None:
        """Ein Schlag. Der erste Taktanfang richtet die Vierergruppen aus."""
        if self.schlaege and zeit <= self.schlaege[-1][0]:
            return
        schritt = 1
        if self.schlaege:
            abstand = zeit - self.schlaege[-1][0]
            if 250_000 <= abstand <= 1_500_000:
                if self._abstaende and abstand > 1.6 * median(self._abstaende):
                    schritt = round(abstand / median(self._abstaende))
                else:
                    self._abstaende.append(abstand)
            elif abstand > 1_500_000:
                schritt = max(1, round(abstand / 60e6 * self.bpm))
        self.nummer += schritt
        if taktanfang:
            # Beim ersten Taktanfang ausrichten. Später nur, wenn wirklich vier Schläge je Takt vergangen sind.
            if self._takt_nr is None or self.nummer - self._takt_nr == 4:
                self.nummer += -self.nummer % 4
            self._takt_nr = self.nummer
        self.schlaege.append((zeit, self.nummer))

    def lautheit(self, wert: int) -> None:
        """Lautheit, kommt vor dem Spektrum zum selben Zeitpunkt."""
        self._laut_jetzt = _amplitude(wert)

    def spektrum(self, zeit: int, werte: list[int]) -> None:
        """Ein Spektrum. Daraus folgen Energie und Musikteil, gleiche Regeln wie beim Mikrofon."""
        d = 0.05 if self._vorher is None else (zeit - self._vorher) / 1e6
        if d <= 0:
            return
        d = min(d, 0.5)
        self._vorher = zeit
        amp = [_amplitude(w) for w in werte]
        bass = sum(a * a for a in amp[: self._bass_bins]) ** 0.5
        laut = max(self._laut_jetzt, sum(a * a for a in amp) ** 0.5)
        self._bass_kurz += (bass - self._bass_kurz) * min(1, d / 0.35)
        self._laut_kurz += (laut - self._laut_kurz) * min(1, d / 0.35)
        self._bass_lang = max(self._bass_lang * exp(-d / 25), self._bass_kurz)
        self._laut_lang = max(self._laut_lang * exp(-d / 25), self._laut_kurz)
        anstieg = max(0.0, laut - self._alt) / max(self._laut_lang, LEISE)
        self._alt = laut
        self._dichte += (anstieg - self._dichte) * min(1, d / 1.5)
        self._dichte_lang = max(self._dichte_lang * exp(-d / 30), self._dichte)
        b = _klemme(1.25 * self._bass_kurz / max(self._bass_lang, LEISE))
        p = _klemme(1.25 * self._laut_kurz / max(self._laut_lang, LEISE))
        e = 0.4 * b + 0.25 * p + 0.35 * _klemme(self._dichte / self._dichte_lang)
        self._energie += (e - self._energie) * min(1, d / 1.2)
        self._still = self._still + d if laut < LEISE else 0.0
        self._ordne_ein(zeit, b, p)
        if not self.bilder or zeit - self.bilder[-1].zeit >= 95_000 or self._teil != self.bilder[-1].teil:
            self.bilder.append(Bild(zeit, self._teil, self._energie, b, p))

    def _wechsle(self, teil: int, zeit: int) -> None:
        if teil != self._teil:
            self._teil, self._teil_seit = teil, zeit

    def _ordne_ein(self, t: int, bass: float, pegel: float) -> None:
        schlag = 60e6 / self.bpm
        if bass > 0.42:
            self._da_seit = t if self._da_seit is None else self._da_seit
        else:
            self._da_seit = None
        if self._still > 2:
            self._weg_seit = None
            return self._wechsle(STILLE, t)
        weg = 0 if self._weg_seit is None else t - self._weg_seit
        if self._da_seit is not None:
            if weg > 6 * schlag and bass > 0.6:
                self._weg_seit = None
                return self._wechsle(DROP, t)
            if t - self._da_seit > 2 * schlag:
                self._weg_seit = None
        elif self._weg_seit is None:
            self._weg_seit = t
        if self._teil == DROP and t - self._teil_seit < 32 * schlag and weg < 3 * schlag:
            return None
        if weg > 4 * schlag:
            return self._wechsle(AUFBAU if self._dichte > 0.6 * self._dichte_lang and pegel > 0.45 else RUHIG, t)
        if self._teil != STILLE and t - self._teil_seit < 8 * schlag:
            return None
        if weg == 0:
            self._wechsle(GROOVE if self._energie > (0.36 if self._teil == GROOVE else 0.45) else RUHIG, t)
        return None

    def ausschnitt(self, jetzt: int) -> tuple[list[tuple[int, int]], list[Bild]]:
        """Was das Gerät als Nächstes braucht."""
        i = bisect_left(self.schlaege, (jetzt - 1_000_000, 0))
        schlaege = list(self.schlaege)[i : i + 18]
        bilder = list(self.bilder)
        j = 0
        while j + 1 < len(bilder) and bilder[j + 1].zeit <= jetzt:
            j += 1
        return schlaege, bilder[j : j + 14]

    def naechster_schlag(self, zeit: int) -> int:
        """Zeitpunkt des ersten Schlags ab zeit, sonst zeit selbst."""
        i = bisect_left(self.schlaege, (zeit - 100_000, 0))
        if i < len(self.schlaege) and self.schlaege[i][0] - zeit < 1_000_000:
            return self.schlaege[i][0]
        return zeit


# ---------- Farben ----------
def _hex(h: float, s: float, v: float) -> str:
    return "#" + "".join(f"{round(c * 255):02x}" for c in colorsys.hsv_to_rgb(h % 1, s, v))


def lichtfarben(farben: list[tuple[int, int, int] | list[int] | None]) -> list[str] | None:
    """Drei kräftige Lichtfarben aus den Farben eines Covers. Graue Cover ergeben None."""
    toene: list[tuple[float, float]] = []
    for f in farben:
        if not f:
            continue
        h, s, v = colorsys.rgb_to_hsv(*(c / 255 for c in f))
        if s < 0.18 or v < 0.08:
            continue
        if all(min(abs(h - a), 1 - abs(h - a)) > 0.07 for a, _ in toene):
            toene.append((h, s))
    if not toene:
        return None
    h1, s1 = toene[0]
    h2, s2 = toene[1] if len(toene) > 1 else (h1 + 0.42, s1)
    h3 = toene[2][0] if len(toene) > 2 else h1 - 0.08
    return [_hex(h1, max(0.8, s1), 1), _hex(h2, max(0.75, s2), 1), _hex(h3, 1, 0.6)]


# ---------- Songtexte ----------
_ZEILE = re.compile(r"((?:\[\d+:\d+(?:[.:]\d+)?\])+)(.*)")
_ZEIT = re.compile(r"\[(\d+):(\d+)(?:[.:](\d+))?\]")


def einwuerfe(lrc: str, woerter: list[list], abstand: int = 30_000) -> list[tuple[int, str, int]]:
    """Stellen im Text, an denen eine Szene passt: (Millisekunden im Titel, Cue, Schläge).

    Höchstens eine je 30 Sekunden. Zeilen, die sich wiederholen, haben Vorrang, das ist meist der Refrain.
    """
    zeilen: list[tuple[int, str]] = []
    for roh in lrc.splitlines():
        if not (m := _ZEILE.match(roh.strip())):
            continue
        text = " ".join(re.sub(r"<[^>]*>", " ", m[2]).lower().split())
        for z in _ZEIT.finditer(m[1]):
            bruch = z[3] or "0"
            zeilen.append((int(z[1]) * 60_000 + int(z[2]) * 1000 + int(float(f"0.{bruch}") * 1000), text))
    zeilen.sort()
    treffer = []
    for zeit, text in zeilen:
        for wort, cue, schlaege in woerter:
            if re.search(rf"(?<!\w){re.escape(wort.lower())}(?!\w)", text):
                treffer.append((-sum(t == text for _, t in zeilen), zeit, cue, schlaege))
                break
    gewaehlt: list[tuple[int, str, int]] = []
    for _, zeit, cue, schlaege in sorted(treffer):
        if all(abs(zeit - z) >= abstand for z, _, _ in gewaehlt):
            gewaehlt.append((zeit, cue, schlaege))
    return sorted(gewaehlt)
