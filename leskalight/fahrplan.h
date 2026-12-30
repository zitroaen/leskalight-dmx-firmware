// Fahrplan aus Music Assistant: kommende Schlaege und Musikteile mit Zeitpunkt, in Sekunden der Uhr dieses Geraets.
// Home Assistant schickt ihn per UDP etwas voraus. Ohne Arduino-Teile, getestet in test/fahrplan_test.cpp.
#pragma once
#include "ArduinoJson.h"
#include "takt.h"

class Fahrplan {
 public:
  static const int S = 32, B = 24, E = 4;
  struct Schlag { double t; double nr; };
  struct Bild { double t; Teil teil; float energie, bass, pegel; };
  struct Einwurf { double t; char cue[32]; int schlaege; };
  int ns = 0, nb = 0, ne = 0;
  double bps = 2, empfangen = -100;
  bool spielt = false;
  uint32_t drops = 0;

  // {"play":1,"bpm":124,"beats":[[ms,nr],...],"frames":[[ms,teil,energie,bass,pegel],...],"bumps":[[ms,"Feuer",8]]}, Zeiten in Millisekunden
  bool nimm(JsonObjectConst d, double jetzt) {
    if (!d["play"].is<int>()) return false;
    empfangen = jetzt; spielt = d["play"].as<int>() != 0;
    if (!spielt) { ns = nb = ne = 0; return true; }
    float b = d["bpm"] | 0.0f; if (b >= 40 && b <= 240) bps = b / 60;
    int n = 0;
    for (JsonVariantConst x : d["beats"].as<JsonArrayConst>()) {
      Schlag s = {x[0].as<double>() / 1000, x[1].as<double>()};
      if (n >= S || (n && (s.t <= schlag[n - 1].t || s.nr <= schlag[n - 1].nr))) break;
      schlag[n++] = s;
    }
    ns = n; n = 0;
    for (JsonVariantConst x : d["frames"].as<JsonArrayConst>()) {
      int q = x[1] | -1;
      if (n >= B || q < 0 || q >= TEILE || (n && x[0].as<double>() / 1000 <= bild[n - 1].t)) break;
      bild[n++] = {x[0].as<double>() / 1000, (Teil)q, anteil(x[2]), anteil(x[3]), anteil(x[4])};
    }
    nb = n; ne = 0;
    for (JsonVariantConst x : d["bumps"].as<JsonArrayConst>()) if (ne < E) {
      Einwurf &e = einwurf[ne]; e.t = x[0].as<double>() / 1000; e.schlaege = x[2] | 8;
      snprintf(e.cue, sizeof e.cue, "%s", x[1] | "");
      if (e.t > einwurfZuletzt + 0.4 && e.schlaege >= 1 && e.schlaege <= 64) ne++;
    }
    return true;
  }
  bool gueltig(double t) const { return spielt && t - empfangen < 3; }
  bool hatTakt(double t) const { return gueltig(t) && ns >= 2 && t < schlag[ns - 1].t + 3 && t > schlag[0].t - 6; }

  double schlagBei(double t) const {
    if (t <= schlag[0].t) return schlag[0].nr - (schlag[0].t - t) * bps;
    for (int i = 1; i < ns; i++) if (t < schlag[i].t) return schlag[i - 1].nr + (schlag[i].nr - schlag[i - 1].nr) * (t - schlag[i - 1].t) / (schlag[i].t - schlag[i - 1].t);
    return schlag[ns - 1].nr + (t - schlag[ns - 1].t) * bps;
  }
  float bpm() const { return bps * 60; }
  // Stand zum Zeitpunkt t. Bilder, die vorbei sind, gelten weiter, bis das naechste an der Reihe ist.
  const Bild &bildBei(double t) {
    int i = 0; while (i < nb && bild[i].t <= t) i++;
    if (i) { if (bild[i - 1].teil == T_DROP && jetzt.teil != T_DROP) drops++; jetzt = bild[i - 1]; }
    return jetzt;
  }
  const Einwurf *faellig(double t) {
    for (int i = 0; i < ne; i++) if (t >= einwurf[i].t && t < einwurf[i].t + 1 && einwurf[i].t > einwurfZuletzt + 0.4) { einwurfZuletzt = einwurf[i].t; return &einwurf[i]; }
    return nullptr;
  }
 private:
  Schlag schlag[S]; Bild bild[B], jetzt = {0, T_RUHIG, 0.4f, 0, 0}; Einwurf einwurf[E]; double einwurfZuletzt = -100;
  static float anteil(JsonVariantConst v) { float x = v | 0.0f; return x < 0 || x != x ? 0 : x > 1 ? 1 : x; }
};
