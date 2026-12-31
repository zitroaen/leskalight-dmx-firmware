// Rig: welche Lampen es gibt und wie aus Farbe, Helligkeit und Winkel DMX-Werte werden.
// Ohne Arduino-Teile, damit sich alles am PC testen laesst (test/rig_test.cpp).
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "ArduinoJson.h"

const int MAX_FIXTURES = 32, MAX_KANAELE = 32, MAX_TYPES = 24;
const size_t MAX_RIG_BYTES = 16000;

// Funktion eines Kanals. Die Namen stehen so auch in der gespeicherten Datei.
enum Funktion : uint8_t { F_FIXED, F_PAN, F_PAN_FINE, F_TILT, F_TILT_FINE, F_SPEED, F_DIMMER, F_STROBE,
                          F_RED, F_GREEN, F_BLUE, F_WHITE, F_AMBER, F_UV, F_ROTATION, F_FOG, F_EFFECT, F_EFFECT_SPEED, F_SPARKLE, F_ANZAHL };
const char *const FUNKTION_NAME[F_ANZAHL] = {"fixed", "pan", "pan_fine", "tilt", "tilt_fine", "speed", "dimmer", "strobe",
                                             "red", "green", "blue", "white", "amber", "uv", "rotation", "fog", "effect", "effect_speed", "sparkle"};

// Effekte, die eine Lampe mit eigenen LEDs selbst rechnet. Welcher DMX-Wert sie einschaltet, steht im Fixture Type.
enum Effekt : uint8_t { FX_NONE, FX_FIRE, FX_RAINBOW, FX_METEOR, FX_RUN_UP, FX_RUN_DOWN, FX_VU, FX_VU_RAINBOW, EFFEKTE };
const char *const EFFEKT_NAME[EFFEKTE] = {"none", "fire", "rainbow", "meteor", "run_up", "run_down", "vu", "vu_rainbow"};
inline bool eigeneFarbe(Effekt e) { return e == FX_FIRE || e == FX_RAINBOW || e == FX_VU_RAINBOW; }

const char *const ROLLEN_NAME[] = {"all", "mover", "wash", "strobe", "effect", "pixel", "fog"};

struct Kanal { Funktion f; uint8_t aus, min, max; };   // "aus" gilt bei Wert 0, sonst min bis max

struct Fixture {
  int id, adresse, kanaele;
  uint8_t rolle;                                            // Nummer in ROLLEN_NAME
  float panBereich, tiltBereich, panVersatz, tiltVersatz;   // in Grad
  float panTempo, tiltTempo;                                // Grad je Sekunde, so schnell folgen die Motoren
  bool panUmkehr, tiltUmkehr;
  bool getrennt;                                            // eigene Punkte je Farbe, mischt nicht
  uint32_t ip; int leds, ab;                                // WLED-Geraet statt DMX, leds = 0 heisst DMX. ab: erste LED, ab 0
  uint32_t kann;                                            // Bit je Funktion
  Kanal k[MAX_KANAELE];
  uint8_t fxKanal[EFFEKTE], fxWert[EFFEKTE];                // Kanal ab 1 (0 = kann er nicht) und Wert je Effekt
  int fxLeds;                                               // so viele LEDs durchlaeuft ein Effekt, 0 = unbekannt
  bool hat(Funktion f) const { return kann & (1u << f); }
};

struct Rig { int anzahl = 0; Fixture f[MAX_FIXTURES]; };

// Was eine Lampe tun soll, unabhaengig vom Modell. Winkel in Grad: Pan 0 = nach vorne, Tilt 0 = senkrecht nach oben.
struct Zustand { float dim = 0, r = 0, g = 0, b = 0, uv = 0, strobe = 0, rot = 0, pan = 0, tilt = 0, nebel = 0;
                 Effekt fx = FX_NONE; float fxSek = 2, funkeln = 0; };   // fxSek: Dauer eines Durchlaufs in Sekunden

inline float grenze(float x, float a, float b) { return x < a ? a : x > b ? b : x; }   // NaN wird vorher aussortiert

// ---------- Datei lesen und pruefen ----------
inline int byteWert(JsonVariantConst v, int sonst) { return v.isNull() ? sonst : v.is<int>() && v.as<int>() >= 0 && v.as<int>() <= 255 ? v.as<int>() : -1; }

// Liefert true oder eine verstaendliche Meldung in fehler
inline bool liesRig(JsonVariantConst d, Rig &rig, char *fehler, size_t n) {
  JsonArrayConst types = d["types"], fixtures = d["fixtures"];
  if (d["format"] != 1 || types.isNull() || fixtures.isNull()) { snprintf(fehler, n, "Die Datei hat nicht das erwartete Format"); return false; }
  if (types.size() > MAX_TYPES) { snprintf(fehler, n, "Höchstens %d Fixture Types", MAX_TYPES); return false; }
  if (fixtures.size() > MAX_FIXTURES) { snprintf(fehler, n, "Höchstens %d Fixtures", MAX_FIXTURES); return false; }

  for (JsonObjectConst t : types) {
    const char *id = t["id"] | "", *name = t["name"] | "";
    if (!*id || !*name) { snprintf(fehler, n, "Ein Fixture Type hat keinen Namen"); return false; }
    int gleich = 0;
    for (JsonObjectConst u : types) gleich += !strcmp(u["id"] | "", id);
    if (gleich > 1) { snprintf(fehler, n, "Fixture Type „%.40s“ gibt es doppelt", name); return false; }
    float p = t["pan"] | 0.0f, q = t["tilt"] | 0.0f;
    if (!(p >= 0 && p <= 1080 && q >= 0 && q <= 1080)) { snprintf(fehler, n, "%.40s: Drehbereich 0 bis 1080 Grad", name); return false; }
    if (t["wled"] | false) continue;                       // WLED hat keine Kanaele
    JsonArrayConst modes = t["modes"];
    if (modes.size() < 1 || modes.size() > 8) { snprintf(fehler, n, "%.40s: 1 bis 8 Modi", name); return false; }
    for (JsonObjectConst m : modes) {
      JsonArrayConst ch = m["channels"];
      if (ch.size() < 1 || ch.size() > MAX_KANAELE) { snprintf(fehler, n, "%.40s: 1 bis %d Kanäle", name, MAX_KANAELE); return false; }
      int nr = 0;
      for (JsonObjectConst c : ch) {
        nr++;
        bool bekannt = false;
        for (int i = 0; i < F_ANZAHL; i++) bekannt |= !strcmp(c["f"] | "", FUNKTION_NAME[i]);
        if (!bekannt) { snprintf(fehler, n, "%.40s, Kanal %d: unbekannte Funktion", name, nr); return false; }
        if (byteWert(c["off"], 0) < 0 || byteWert(c["min"], 0) < 0 || byteWert(c["max"], 255) < 0) {
          snprintf(fehler, n, "%.40s, Kanal %d: Werte 0 bis 255", name, nr); return false;
        }
        for (JsonPairConst e : c["effects"].as<JsonObjectConst>()) {
          bool gibt = false;
          for (int i = 1; i < EFFEKTE; i++) gibt |= !strcmp(e.key().c_str(), EFFEKT_NAME[i]);
          if (!gibt || e.value().isNull() || byteWert(e.value(), 0) < 0) { snprintf(fehler, n, "%.40s, Kanal %d: Effekt nicht lesbar", name, nr); return false; }
        }
      }
    }
  }

  rig.anzahl = 0;
  for (JsonObjectConst x : fixtures) {
    Fixture &f = rig.f[rig.anzahl];
    f = Fixture();
    const char *name = x["name"] | "?";
    f.id = x["id"] | 0;
    if (f.id < 1) { snprintf(fehler, n, "%.40s: Nummer fehlt", name); return false; }
    for (int i = 0; i < rig.anzahl; i++) if (rig.f[i].id == f.id) { snprintf(fehler, n, "Nummer %d gibt es doppelt", f.id); return false; }
    JsonObjectConst typ;
    for (JsonObjectConst t : types) if (!strcmp(t["id"] | "", x["type"] | "")) typ = t;
    if (typ.isNull()) { snprintf(fehler, n, "%.40s: Fixture Type fehlt", name); return false; }
    for (int i = 0; i < 7; i++) if (!strcmp(typ["role"] | "", ROLLEN_NAME[i])) f.rolle = i;
    if (typ["wled"] | false) {
      unsigned a, b, c, e; char rest;
      f.leds = x["leds"] | 0;
      if (sscanf(x["host"] | "", "%u.%u.%u.%u%c", &a, &b, &c, &e, &rest) != 4 || a > 255 || b > 255 || c > 255 || e > 255) { snprintf(fehler, n, "%.40s: IP-Adresse fehlt, zum Beispiel 192.168.1.60", name); return false; }
      if (f.leds < 1 || f.leds > 1000) { snprintf(fehler, n, "%.40s: 1 bis 1000 LEDs", name); return false; }
      f.ab = (x["start"] | 1) - 1;
      if (f.ab < 0 || f.ab + f.leds > 3000) { snprintf(fehler, n, "%.40s: Erste LED muss zwischen 1 und %d liegen", name, 3001 - f.leds); return false; }
      f.ip = a << 24 | b << 16 | c << 8 | e;
      f.kann = 1u << F_RED | 1u << F_GREEN | 1u << F_BLUE;
      rig.anzahl++; continue;
    }
    f.getrennt = typ["separate"] | !strcmp(typ["id"] | "", "hellball-3");   // aeltere Rigs kennen das Feld noch nicht
    int mode = x["mode"] | 0;
    if (mode < 0 || mode >= (int)typ["modes"].size()) { snprintf(fehler, n, "%.40s: Modus gibt es nicht", name); return false; }
    for (JsonObjectConst c : typ["modes"][mode]["channels"].as<JsonArrayConst>()) {
      Kanal &k = f.k[f.kanaele++];
      for (int i = 0; i < F_ANZAHL; i++) if (!strcmp(c["f"] | "", FUNKTION_NAME[i])) k.f = (Funktion)i;
      k.aus = byteWert(c["off"], 0); k.min = byteWert(c["min"], 0); k.max = byteWert(c["max"], 255);
      f.kann |= 1u << k.f;
      for (int i = 1; i < EFFEKTE; i++) if (k.f == F_EFFECT && !c["effects"][EFFEKT_NAME[i]].isNull()) { f.fxKanal[i] = f.kanaele; f.fxWert[i] = byteWert(c["effects"][EFFEKT_NAME[i]], 0); }
      if (k.f == F_EFFECT_SPEED) f.fxLeds = (int)grenze(c["leds"] | 0, 0, 1000);
    }
    f.adresse = x["address"] | 0;
    if (f.adresse < 1 || f.adresse + f.kanaele - 1 > 512) { snprintf(fehler, n, "%.40s: Adresse muss zwischen 1 und %d liegen", name, 513 - f.kanaele); return false; }
    f.panBereich = typ["pan"] | 0.0f; f.tiltBereich = typ["tilt"] | 0.0f;
    f.panTempo = grenze(typ["panSpeed"] | 160.0f, 10, 2000); f.tiltTempo = grenze(typ["tiltSpeed"] | 110.0f, 10, 2000);
    f.panVersatz = x["panOffset"] | 0.0f; f.tiltVersatz = x["tiltOffset"] | 0.0f;
    if (!(fabsf(f.panVersatz) <= 540 && fabsf(f.tiltVersatz) <= 540)) { snprintf(fehler, n, "%.40s: Versatz zu groß", name); return false; }
    f.panUmkehr = x["panInvert"] | false; f.tiltUmkehr = x["tiltInvert"] | false;
    rig.anzahl++;
  }
  return true;
}

// ---------- Zustand in DMX-Werte umrechnen ----------
inline uint16_t winkelWert(float grad, float versatz, bool umkehr, float bereich) {
  if (bereich <= 0) return 32768;
  float x = 0.5f + ((umkehr ? -grad : grad) + versatz) / bereich;
  return (uint16_t)(grenze(x, 0, 1) * 65535 + 0.5f);
}

// dmx zeigt auf den Startcode, dmx[1] ist Kanal 1
inline void rechne(const Fixture &f, const Zustand &z, uint8_t *dmx) {
  float r = grenze(z.r, 0, 1), g = grenze(z.g, 0, 1), b = grenze(z.b, 0, 1), w = 0, a = 0, uv = grenze(z.uv, 0, 1);
  float dim = grenze(z.dim, 0, 1);
  // Weissen und bernsteinfarbenen Anteil auf die eigenen LEDs legen
  if (f.hat(F_WHITE)) { w = fminf(r, fminf(g, b)); r -= w; g -= w; b -= w; }
  if (f.hat(F_AMBER)) { a = fminf(r, 2 * g); r -= a; g -= a / 2; }
  float farbe = dim <= 0 ? 0 : f.hat(F_DIMMER) ? 1 : dim;   // ohne Dimmer-Kanal dimmen die Farben selbst
  // Effekte mit eigenen Farben lassen sich nicht dimmen. Soll es dunkler sein, leuchtet die Lampe stattdessen einfarbig.
  Effekt fx = dim <= 0 || !f.fxKanal[z.fx] || (eigeneFarbe(z.fx) && !f.hat(F_DIMMER) && dim < 0.3f) ? FX_NONE : z.fx;
  uint16_t pan = winkelWert(z.pan, f.panVersatz, f.panUmkehr, f.panBereich);
  uint16_t tilt = winkelWert(z.tilt, f.tiltVersatz, f.tiltUmkehr, f.tiltBereich);

  for (int i = 0; i < f.kanaele; i++) {
    const Kanal &k = f.k[i];
    float v = 0;
    uint8_t &ziel = dmx[f.adresse + i];
    switch (k.f) {
      case F_PAN: ziel = pan >> 8; continue;
      case F_PAN_FINE: ziel = pan & 255; continue;
      case F_TILT: ziel = tilt >> 8; continue;
      case F_TILT_FINE: ziel = tilt & 255; continue;
      case F_DIMMER: v = dim; break;
      case F_STROBE: v = dim > 0 ? z.strobe : 0; break;
      case F_RED: v = r * farbe; break;
      case F_GREEN: v = g * farbe; break;
      case F_BLUE: v = b * farbe; break;
      case F_WHITE: v = w * farbe; break;
      case F_AMBER: v = a * farbe; break;
      case F_UV: v = uv * farbe; break;
      case F_ROTATION: v = z.rot; break;
      case F_FOG: v = z.nebel; break;
      case F_SPARKLE: v = dim > 0 ? z.funkeln * dim : 0; break;
      case F_EFFECT: ziel = fx && f.fxKanal[fx] == i + 1 ? f.fxWert[fx] : k.aus; continue;
      case F_EFFECT_SPEED:
        if (!fx) break;
        if (f.fxLeds) {                                    // Wert = 255 minus Millisekunden je Schritt, so dauert ein Durchlauf genau fxSek
          float ms = fx == FX_FIRE ? 15 : z.fxSek * 1000 / (fx == FX_RAINBOW ? 256 / 3.0f : fx == FX_METEOR ? 2 * f.fxLeds : f.fxLeds);
          ziel = (uint8_t)lroundf(grenze(255 - ms, 0, 255)); continue;
        }
        v = grenze(1 - log2f(grenze(z.fxSek, 0.25f, 16) * 4) / 6, 0.01f, 1); break;
      default: break;                                      // fixed und speed: immer der feste Wert
    }
    v = grenze(v, 0, 1);
    ziel = v <= 0 ? k.aus : (uint8_t)lroundf(k.min + (k.max - k.min) * v);
  }
}

// Ein Feld aus einer Live-Anweisung uebernehmen, wenn es dabei ist und eine Zahl ist
inline void nimm(JsonObjectConst d, const char *name, float &ziel, float a, float b) {
  if (d[name].is<float>()) { float x = d[name]; if (!isnan(x)) ziel = grenze(x, a, b); }
}
inline void nimmZustand(JsonObjectConst d, Zustand &z) {
  nimm(d, "dim", z.dim, 0, 1); nimm(d, "r", z.r, 0, 1); nimm(d, "g", z.g, 0, 1); nimm(d, "b", z.b, 0, 1);
  nimm(d, "uv", z.uv, 0, 1); nimm(d, "strobe", z.strobe, 0, 1); nimm(d, "rot", z.rot, 0, 1);
  nimm(d, "sparkle", z.funkeln, 0, 1); nimm(d, "fxSec", z.fxSek, 0.2f, 30);
  for (int i = 0; i < EFFEKTE; i++) if (!strcmp(d["fx"] | "", EFFEKT_NAME[i])) z.fx = (Effekt)i;
  nimm(d, "pan", z.pan, -540, 540); nimm(d, "tilt", z.tilt, -540, 540);
}
