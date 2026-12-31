"""Aus den Musikdaten von Music Assistant wird ein Fahrplan: Schläge und Musikteile mit Zeitpunkt.

Ohne Home Assistant, damit es sich einzeln testen lässt. Alle Zeiten sind Mikrosekunden der eigenen Uhr.
"""

from __future__ import annotations

import colorsys
import re
from bisect import bisect_left
from collections import deque
from dataclasses import dataclass
from math import ceil, exp, log
from statistics import median
from typing import Any

STILLE, RUHIG, GROOVE, AUFBAU, DROP = range(5)
LEISE = 0.01
VOLL = 65535
VERZUG = 15_000  # so viele Mikrosekunden zu spät zeigt das Spektrum einen Schlag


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


class Taktsuche:
    """Findet Tempo und Schläge im Spektrum, wenn Music Assistant keine liefert.

    Alle 25 ms kommt ein Bild. Aus dem, was gerade neu einsetzt, folgt das Tempo (Selbstähnlichkeit) und die Lage
    der Schläge. Eine Uhr läuft im Takt mit und wird sanft nachgestellt. Gleiches Verfahren wie takt.h im Gerät.
    """

    N = 256  # Bilder, 6,4 Sekunden
    RASTER = 25_000

    def __init__(self) -> None:
        self.nullpunkt: float | None = None  # Zeitpunkt des Schlags mit der Nummer 0
        self.laenge = 500_000.0  # Mikrosekunden je Schlag
        self.sicher = 0.0
        self.fest = False  # einmal gefunden
        self.leere()

    def leere(self) -> None:
        """Sprung oder neuer Titel. Die Uhr läuft weiter, bis das neue Tempo feststeht."""
        self._kurve: deque[float] = deque(maxlen=self.N)
        self._wucht: deque[float] = deque(maxlen=self.N)
        self._gedaechtnis: Any = None
        self._gewicht = self._los = 0.0
        self.schlaege: deque[tuple[int, int]] = deque(maxlen=600)  # feste Schläge bis zum Ende des Gehörten
        self._ende = 0
        self._alt = [0.0, 0.0, 0.0]
        self._mittel = [0.0, 0.0, 0.0]
        self._vor: deque[tuple[float, float]] = deque([(0.0, 0.0)] * 2, maxlen=2)
        self._lang = [LEISE, LEISE]
        self._seit = 0
        self._anders = 0
        self._kandidat = 0.0
        self._lage_anders = 0.0
        self.sicher = 0.0

    def nummer(self, zeit: float) -> float:
        """Schlagnummer zu einem Zeitpunkt, ganzzahlig auf dem Schlag."""
        return 0.0 if self.nullpunkt is None else (zeit - self.nullpunkt) / self.laenge

    def zeitpunkt(self, nummer: int) -> int:
        """Umgekehrt: Zeitpunkt eines Schlags."""
        return round((self.nullpunkt or 0) + nummer * self.laenge)

    def nimm(self, zeit: int, amp: list[float]) -> None:
        """Ein Bild auswerten."""
        if self._ende and not 0 < zeit - self._ende < 200_000:
            self.leere()
        baender = [sum(a * a for a in amp[i:j]) ** 0.5 for i, j in ((0, 2), (2, 10), (10, len(amp)))]
        neu = 0.0
        for i, gewicht in enumerate((1.0, 0.45, 0.35)):
            self._mittel[i] += (baender[i] - self._mittel[i]) * 0.01
            pegel = log(1 + 12 * baender[i] / (self._mittel[i] + 1e-4))
            hub = pegel - self._alt[i]
            self._alt[i] += hub * (0.95 if hub > 0 else 0.55)
            neu += gewicht * hub if hub > 0.12 else 0
        gesamt = sum(baender)
        self._lang = [max(self._lang[0] * 0.9992, baender[0]), max(self._lang[1] * 0.9992, gesamt)]
        qb, qg = min(1.5, (baender[0] / self._lang[0]) ** 2), min(1.5, (gesamt / self._lang[1]) ** 2)
        wucht = 0.5 * max(0.0, qb - min(v[0] for v in self._vor)) + max(0.0, qg - min(v[1] for v in self._vor))
        self._vor.append((qb, qg))
        leise = gesamt < LEISE
        # Fehlende Bilder auffüllen, damit das Raster stimmt
        for _ in range(min(9, max(1, round((zeit - self._ende) / self.RASTER) if self._ende else 1)) - 1):
            self._kurve.append(0.0)
            self._wucht.append(0.0)
        self._kurve.append(0.0 if leise else neu)
        self._wucht.append(0.0 if leise else wucht)
        self._ende = zeit
        self._seit += 1
        if self._seit % 20 == 0 and len(self._kurve) >= 120:
            self._bestimme()
            self._halte_fest()

    def _halte_fest(self) -> None:
        """Schläge bis hierher festschreiben. Der Ton kommt Sekunden voraus, spätere Korrekturen gelten erst ab hier."""
        if not self.fest:
            return
        zuletzt, nr_alt = self.schlaege[-1] if self.schlaege else (self._ende - 6_000_000, 0)
        nr = round(self.nummer(zuletzt)) + 1
        if self.schlaege and nr <= nr_alt:
            self.nullpunkt -= ceil((nr_alt + 1 - nr) / 4) * 4 * self.laenge
            nr += ceil((nr_alt + 1 - nr) / 4) * 4
        while (zeit := self.zeitpunkt(nr)) <= self._ende:
            if zeit - zuletzt > 0.6 * self.laenge:
                self.schlaege.append((zeit, nr))
            nr += 1

    def ausschnitt(self, von: int, anzahl: int) -> list[tuple[int, int]]:
        """Schläge ab einem Zeitpunkt, über das Gehörte hinaus fortgesetzt. Leer, wenn der Takt nicht klar ist."""
        if not self.schlaege or von - self._ende > 3_000_000:
            return []
        liste = [s for s in self.schlaege if s[0] >= von][:anzahl]
        nr = self.schlaege[-1][1]
        while len(liste) < anzahl:
            nr += 1
            if (zeit := self.zeitpunkt(nr)) >= von:
                liste.append((zeit, nr))
        return liste

    def _bestimme(self) -> None:
        import numpy as np  # noqa: PLC0415

        raster = self.RASTER / 1e6
        k = np.fromiter(self._kurve, float)
        if k[-40:].max() <= 0:
            self.sicher *= 0.8
            return
        k = np.convolve(k, (0.25, 0.5, 0.25), "same")
        k -= k.mean()
        n = len(k)
        bis = ceil(60 / (80 * raster))
        grenze = min(4 * bis + 4, n - 30)
        spektrum = np.fft.rfft(k, 2 * n)
        acf = np.fft.irfft(abs(spektrum) ** 2)[: grenze + 1]
        acf = acf / (acf[0] + 1e-9) * n / (n - np.arange(grenze + 1))
        # Das Raster ist grob, deshalb in feinen Schritten suchen und dazwischen gerade verbinden
        laengen = np.arange(60 / (165 * raster), bis, 0.05)
        stellen = np.arange(grenze + 1)
        wert = np.interp(laengen, stellen, acf)
        for m, g in ((2, 0.7), (4, 0.9)):
            wert = wert + g * np.where(laengen * m <= grenze, np.interp(laengen * m, stellen, acf), 0)
        oktave = np.log2(60 / (laengen * raster) / 122)
        wert = wert * np.exp(-0.5 * (oktave / 0.7) ** 2)
        # Gedächtnis über etwa zehn Sekunden: versetzte Akzente und Pausen im Lied werfen das Tempo nicht um.
        # Stellen, an denen wenig einsetzt, zählen weniger.
        los = float(np.fromiter(self._kurve, float).mean())
        self._los = max(self._los * 0.98, los)
        staerke = min(1.0, los / (self._los * 0.7 + 1e-9))
        wert = wert * staerke
        if self._gedaechtnis is None:
            self._gedaechtnis, self._gewicht = np.zeros(len(wert)), 0.0
        self._gedaechtnis = self._gedaechtnis * (1 - 0.05) + np.maximum(wert, -0.2) * 0.05
        self._gewicht = self._gewicht * (1 - 0.05) + 0.05
        wert = self._gedaechtnis / self._gewicht
        if self.fest:
            wert = np.where(abs(laengen * self.RASTER / self.laenge - 1) < 0.04, wert * 1.2, wert)
        # Nur echte Spitzen zählen, nicht die Flanke eines Tempos knapp außerhalb des Bereichs
        spitze = np.zeros(len(wert), bool)
        spitze[1:-1] = (wert[1:-1] >= wert[:-2]) & (wert[1:-1] >= wert[2:])
        if not spitze.any():
            return
        wert = np.where(spitze, wert, -9.0)
        i = int(wert.argmax())
        self.sicher += (min(1.0, max(0.0, float(wert[i]) / 1.3)) - self.sicher) * 0.4
        if wert[i] < 0.3:
            return
        # Genauer über vier Schläge
        p = float(laengen[i])
        for m in (2, 4):
            z = round(p * m)
            if z + 3 > grenze:
                break
            g = z - 1 + int(acf[z - 1 : z + 2].argmax())
            a, b, c = acf[g - 1 : g + 2]
            krumm = a - 2 * b + c
            p = (g + (min(0.5, max(-0.5, 0.5 * (a - c) / krumm)) if krumm < -1e-6 else 0)) / m
        neu = p * self.RASTER
        if not self.fest:
            self._anders = self._anders + 1 if abs(neu / (self._kandidat or 1) - 1) < 0.03 else 1
            self._kandidat = neu
            if self._anders < 2:
                return
            self.fest, self.laenge, self._lage_anders = True, neu, 9
            self.nullpunkt = self._ende - 64 * neu
        elif abs(neu / self.laenge - 1) < 0.04:
            self._stelle(self.laenge + (neu - self.laenge) * 0.3)
            self._anders = 0
        else:
            self._anders = self._anders + 1 if abs(neu / (self._kandidat or 1) - 1) < 0.03 else 1
            self._kandidat = neu
            if self._anders < 6:
                return
            self._stelle(neu)
            self._anders, self._lage_anders = 0, 9
        # Lage: Kamm über die letzten zwölf Schläge schieben
        w = np.convolve(np.fromiter(self._wucht, float), (1, 2, 3, 2, 1), "same")[::-1] / 9
        per = self.laenge / self.RASTER
        weiten, gewicht = np.arange(12) * per, 0.9 ** np.arange(12)

        def kamm(versatz: np.ndarray) -> np.ndarray:
            ort = versatz[:, None] + weiten
            return (np.interp(ort, np.arange(len(w)), w, right=0) * gewicht).sum(1)

        versatz = np.arange(0, per, per / 60)
        werte = kamm(versatz)
        j = int(werte.argmax())
        a, b, c = werte[j - 1], werte[j], werte[(j + 1) % 60]
        krumm = a - 2 * b + c
        lage = versatz[j] + (0.5 * (a - c) / krumm if krumm < -1e-9 else 0) * per / 60
        ist = self.nummer(self._ende - lage * self.RASTER - VERZUG)
        fehler = ist - round(ist)
        bisher = (self.nummer(self._ende - VERZUG) % 1) * per
        da = float(kamm(np.array([max(0.0, bisher + d) for d in (-1, 0, 1)])).max())
        if abs(fehler) < 0.2:
            self.nullpunkt += fehler * self.laenge * 0.35 * staerke**2
            self._lage_anders *= 0.5
        else:
            self._lage_anders += min(1.0, float(b) / max(da, 1e-6) - 0.99) * staerke**2
            if self._lage_anders > 2:  # springen, wenn es länger besser passt
                self.nullpunkt += fehler * self.laenge
                self._lage_anders = 0

    def _stelle(self, laenge: float) -> None:
        """Tempo ändern, ohne dass der laufende Schlag springt."""
        self.nullpunkt = self._ende - self.nummer(self._ende) * laenge
        self.laenge = laenge

    def taktanfang(self, zeit: int) -> None:
        """Hier beginnt ein neuer Takt (Drop): Nummern so schieben, dass der nächste Schlag durch vier teilbar ist."""
        if self.fest:
            nr = round(self.nummer(zeit))
            self.nullpunkt -= (-nr % 4) * self.laenge


class Fahrplan:
    """Sammelt, was Music Assistant voraus schickt."""

    def __init__(self, bass_bins: int = 2) -> None:
        self._bass_bins = bass_bins
        self._schlaglaenge = 0.0  # aus den gerade laufenden Schlägen, der Ton kommt schon Sekunden früher
        self.suche = Taktsuche()
        self.mitschnitt: deque[tuple[int, list[int]]] = deque(maxlen=4800)  # zwei Minuten für die Diagnose
        self.nummer = 0
        self.leere()

    def leere(self) -> None:
        """Vergessen, was noch kommt (Pause oder Sprung). Die Schlagnummern laufen weiter."""
        self.suche.leere()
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
        self._da_zuletzt = 0

    @property
    def bpm(self) -> float:
        """Tempo der letzten Schläge."""
        if self._abstaende:
            return 60e6 / median(self._abstaende)
        return min(200.0, max(60.0, 60e6 / (self._schlaglaenge or self.suche.laenge)))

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
        amp = [_amplitude(w) for w in werte]
        self.suche.nimm(zeit, amp)
        self.mitschnitt.append((zeit, werte))
        d = 0.05 if self._vorher is None else (zeit - self._vorher) / 1e6
        if d < 0.045:  # für Energie und Musikteil reichen 20 Bilder je Sekunde
            return
        d = min(d, 0.5)
        self._vorher = zeit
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
        # Zwischen zwei Schlägen darf der Bass kurz abfallen, erst nach anderthalb Schlägen gilt er als weg
        if bass > 0.42:
            self._da_seit = t if self._da_seit is None else self._da_seit
            self._da_zuletzt = t
        elif self._da_seit is not None and t - self._da_zuletzt > 1.5 * schlag:
            self._da_seit = None
        if self._still > 2:
            self._weg_seit = None
            return self._wechsle(STILLE, t)
        weg = 0 if self._weg_seit is None else t - self._weg_seit
        if self._da_seit is not None:
            if weg > 6 * schlag and bass > 0.6:
                self._weg_seit = None
                self.suche.taktanfang(t)
                return self._wechsle(DROP, t)
            if t - self._da_seit > 2 * schlag:
                self._weg_seit = None
        elif self._weg_seit is None:
            self._weg_seit = self._da_zuletzt or t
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
        if not self.schlaege or self.schlaege[-1][0] < jetzt - 2_000_000:  # Music Assistant liefert keinen Takt
            self._abstaende.clear()
            schlaege = self.suche.ausschnitt(jetzt - 1_000_000, 18)
            self._schlaglaenge = (schlaege[4][0] - schlaege[0][0]) / (schlaege[4][1] - schlaege[0][1]) if schlaege else 0.0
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


def textzeilen(lrc: str) -> list[tuple[int, str]]:
    """Songtext fürs Mitsingen: (Millisekunden im Titel, Zeile). Leere Zeilen sind Pausen."""
    zeilen = []
    for roh in lrc.splitlines():
        if m := _ZEILE.match(roh.strip()):
            text = " ".join(re.sub(r"<[^>]*>", " ", m[2]).split())
            zeilen += [(int(z[1]) * 60_000 + int(z[2]) * 1000 + int(float(f"0.{z[3] or 0}") * 1000), text) for z in _ZEIT.finditer(m[1])]
    return sorted(zeilen)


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
