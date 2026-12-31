// Show: liest das Show-Format (docs/show-format.md im Hauptprojekt), waehlt selbst Cues aus und rechnet sie live auf die Lampen um.
// Ohne Arduino-Teile, damit sich alles am PC testen laesst (test/show_test.cpp).
#pragma once
#include "rig.h"
#include "takt.h"

enum Position : uint8_t { P_UP, P_FAN, P_CROSS, P_CONVERGE, P_FLOOR, P_CEILING, P_WALL, P_SCATTER, POSITIONEN };
// Glitzern einer Lichterkette: Jede LED hat ihren eigenen Rhythmus, blitzt auf und klingt aus. Ohne Speicher, 0 bis 1.
inline float glitzer(uint32_t led, uint32_t ms, float menge) {
  if (menge <= 0) return 0;
  auto h = [](uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; };
  uint32_t t = ms + (h(led) & 511), runde = t >> 9;         // eine Runde dauert 512 ms
  if ((h(led * 31 + runde * 7919) & 1023) >= menge * 160) return 0;
  float rest = 1 - (t & 511) / 512.0f; return rest * rest;
}

enum Bewegung : uint8_t { B_NONE, B_CIRCLE, B_FIGURE8, B_PAN_SWEEP, B_TILT_SWEEP, B_WAVE, B_CANCAN, B_FLY_OUT, B_BALLYHOO, B_ROCKET, BEWEGUNGEN };
enum Dimmart : uint8_t { D_STATIC, D_PULSE, D_CHASE, D_BUILD, D_SPARKLE, D_STROBE, D_BLINDER, D_BLACKOUT, D_BREATHE, D_ROCKET, D_POLICE, DIMMARTEN };
enum Farbart : uint8_t { C_SOLID, C_SPLIT, C_ALTERNATE, C_CHASE, C_RAINBOW, C_FLICKER, C_ROCKET, C_BLUE, FARBARTEN };
enum Rolle : uint8_t { R_ALL, R_MOVER, R_WASH, R_STROBE, R_EFFECT, R_PIXEL, R_FOG, ROLLEN };
const char *const POSITION_NAME[] = {"up", "fan", "cross", "converge", "floor", "ceiling", "wall", "scatter"};
const char *const BEWEGUNG_NAME[] = {"none", "circle", "figure8", "pan_sweep", "tilt_sweep", "wave", "cancan", "fly_out", "ballyhoo", "rocket"};
const char *const DIMMER_NAME[] = {"static", "pulse", "chase", "build", "sparkle", "strobe", "blinder", "blackout", "breathe", "rocket", "police"};
const char *const FARBE_NAME[] = {"solid", "split", "alternate", "chase", "rainbow", "flicker", "rocket", "blue"};
const char *const FARBROLLE[] = {"primary", "accent", "background", "white"};
const char *const QUELLE_NAME[] = {"", "energy", "bass", "loudness"};

// Ein Regler ist fest (0.5), eine Auswahl fuer die Automatik ([4, 8]) oder haengt an der Musik ({"from":"energy","min":..,"max":..})
// Gespeichert in Hundertsteln, damit eine Show wenig Platz braucht.
struct Hundertstel { int16_t v = 0; Hundertstel &operator=(float x) { v = (int16_t)(x < -300 ? -30000 : lroundf((x > 300 ? 300 : x) * 100)); return *this; } operator float() const { return v / 100.0f; } };
struct Regler { uint8_t quelle = 0, n = 1; Hundertstel w[4]; };

struct Recipe {
  Rolle rolle = R_ALL;
  Position position = P_UP; Regler weite;
  Bewegung bewegung = B_NONE; Regler groesse, tempo, versatz, fluegel, bloecke;
  Dimmart dimmer = D_STATIC; Regler dStaerke, dGroesse, dTempo, dVersatz, dFluegel;
  Farbart farbe = C_SOLID; uint8_t nFarben = 1, farben[4] = {0, 0, 0, 0}; Regler fTempo;
  Regler rotation, uv;
  Effekt fx = FX_NONE; Regler fxTempo, funkeln;             // Effekte, die die Lampe selbst kann
};
const int MAX_RECIPES = 3, MAX_CUES = 40, MAX_PALETTEN = 16, MAX_AUSWAHL = 16;
struct Cue { char name[32]; uint8_t n; Recipe r[MAX_RECIPES]; };
struct Farbe { float r, g, b; };
const int MAX_WOERTER = 64;
struct Einwurf { char wort[14]; uint8_t cue, schlaege; };   // Wort im Songtext -> kurze Szene
struct Palette { char name[24]; Farbe f[4]; };
struct ShowDaten {
  int cues = 0, paletten = 0;
  Cue cue[MAX_CUES]; Palette palette[MAX_PALETTEN];
  uint8_t teil[TEILE][MAX_AUSWAHL], teilN[TEILE] = {};
  char name[32] = ""; int woerter = 0; Einwurf wort[MAX_WOERTER];
};

// ---------- Datei lesen ----------
class ShowLeser {
 public:
  ShowLeser(char *f, size_t n) : fehler(f), nf(n) {}
  bool lies(JsonVariantConst d, ShowDaten &s) {
    if (d["format"] != 1) return sag("Die Show hat nicht das erwartete Format", "");
    JsonObjectConst pal = d["palettes"], cues = d["cues"], teile = d["sections"];
    if (!pal.size() || pal.size() > MAX_PALETTEN) return sag("Zu viele oder keine Paletten", "");
    if (!cues.size() || cues.size() > MAX_CUES) return sag("Zu viele oder keine Cues", "");
    for (JsonPairConst p : pal) {
      Palette &z = s.palette[s.paletten];
      kopiere(z.name, sizeof z.name, p.key().c_str());
      if (p.value().size() != 3) return sag("Eine Palette braucht drei Farben: ", z.name);
      for (int i = 0; i < 3; i++) if (!farbe(p.value()[i] | "", z.f[i])) return sag("Farbe nicht lesbar in ", z.name);
      z.f[3] = {1, 1, 1};
      s.paletten++;
    }
    for (JsonPairConst c : cues) {
      Cue &z = s.cue[s.cues];
      kopiere(z.name, sizeof z.name, c.key().c_str());
      JsonArrayConst a = c.value();
      if (!a.size() || a.size() > MAX_RECIPES) return sag("1 bis 3 Recipes je Cue: ", z.name);
      z.n = 0;
      for (JsonObjectConst r : a) { z.r[z.n] = Recipe(); if (!recipe(r, z.r[z.n])) return sag(problem, z.name); z.n++; }
      s.cues++;
    }
    for (int t = 0; t < TEILE; t++) {
      JsonArrayConst a = teile[TEIL_NAME[t]];
      if (!a.size() || a.size() > MAX_AUSWAHL) return sag("Dieser Musikteil braucht 1 bis 16 Cues: ", TEIL_NAME[t]);
      for (JsonVariantConst v : a) {
        int i = 0; while (i < s.cues && strcmp(s.cue[i].name, v | "")) i++;
        if (i == s.cues) return sag("Diesen Cue gibt es nicht: ", v | "");
        s.teil[t][s.teilN[t]++] = i;
      }
    }
    kopiere(s.name, sizeof s.name, d["name"] | "Ohne Namen");
    for (JsonPairConst b : d["bumps"].as<JsonObjectConst>()) {
      int i = 0; while (i < s.cues && strcmp(s.cue[i].name, b.value()["cue"] | "")) i++;
      if (i == s.cues) return sag("Diesen Cue gibt es nicht: ", b.value()["cue"] | "");
      int schlaege = b.value()["beats"] | 8;
      if (schlaege < 1 || schlaege > 64) return sag("1 bis 64 Schlaege in ", b.key().c_str());
      for (JsonVariantConst w : b.value()["words"].as<JsonArrayConst>()) if (s.woerter < MAX_WOERTER) {
        kopiere(s.wort[s.woerter].wort, sizeof s.wort[0].wort, w | "");
        s.wort[s.woerter].cue = i; s.wort[s.woerter++].schlaege = schlaege;
      }
    }
    return true;
  }
 private:
  char *fehler; size_t nf; const char *problem = "";
  bool sag(const char *a, const char *b) { snprintf(fehler, nf, "%s%.40s", a, b); return false; }
  static void kopiere(char *z, size_t n, const char *q) { snprintf(z, n, "%s", q); }
  static bool farbe(const char *t, Farbe &f) {
    unsigned v; char rest; if (strlen(t) != 7 || sscanf(t, "#%6x%c", &v, &rest) != 1) return false;
    f = {(v >> 16) / 255.0f, (v >> 8 & 255) / 255.0f, (v & 255) / 255.0f}; return true;
  }
  template <class T> bool wort(JsonVariantConst v, const char *const *namen, int n, T &ziel, const char *p) {
    if (v.isNull()) return true;
    for (int i = 0; i < n; i++) if (!strcmp(v | "", namen[i])) { ziel = (T)i; return true; }
    problem = p; return false;
  }
  bool regler(JsonVariantConst v, Regler &z, float sonst, float a, float b) {
    z.w[0] = sonst;
    if (v.isNull()) return true;
    if (v.is<float>()) z.w[0] = v.as<float>();
    else if (v.is<JsonArrayConst>() && v.size() >= 1 && v.size() <= 4) { z.n = v.size(); for (int i = 0; i < z.n; i++) z.w[i] = v[i] | -999.0f; }
    else if (v.is<JsonObjectConst>()) {
      if (!wort(v["from"], QUELLE_NAME, 4, z.quelle, "Unbekannte Quelle in ") || !z.quelle) { problem = "Unbekannte Quelle in "; return false; }
      z.w[0] = v["min"] | -999.0f; z.w[1] = v["max"] | -999.0f;
    } else { problem = "Regler nicht lesbar in "; return false; }
    for (int i = 0; i < (z.quelle ? 2 : z.n); i++) if (!(z.w[i] >= a && z.w[i] <= b)) { problem = "Regler ausserhalb des Bereichs in "; return false; }
    return true;
  }
  bool recipe(JsonObjectConst r, Recipe &z) {
    JsonVariantConst m = r["movement"], d = r["dimmer"], c = r["color"], p = r["pixels"];
    if (!wort(r["group"], ROLLEN_NAME, ROLLEN, z.rolle, "Unbekannte Gruppe in ") || !wort(r["position"], POSITION_NAME, POSITIONEN, z.position, "Unbekannte Position in ") ||
        !wort(m["effect"], BEWEGUNG_NAME, BEWEGUNGEN, z.bewegung, "Unbekannte Bewegung in ") || !wort(d["effect"], DIMMER_NAME, DIMMARTEN, z.dimmer, "Unbekannter Dimmer-Effekt in ") ||
        !wort(c["effect"], FARBE_NAME, FARBARTEN, z.farbe, "Unbekannter Farb-Effekt in ") || !wort(p["effect"], EFFEKT_NAME, EFFEKTE, z.fx, "Unbekannter Pixel-Effekt in ")) return false;
    if (!regler(r["open"], z.weite, 1, 0, 1.5f) || !regler(m["size"], z.groesse, 0.5f, 0, 1) || !regler(m["rate"], z.tempo, 8, 0.25f, 128) ||
        !regler(m["spread"], z.versatz, z.bewegung == B_WAVE ? 1 : 0, 0, 4) || !regler(m["wings"], z.fluegel, 1, 1, 8) || !regler(m["blocks"], z.bloecke, 1, 1, 8) ||
        !regler(d["intensity"], z.dStaerke, 1, 0, 1) || !regler(d["size"], z.dGroesse, 0.7f, 0, 1) || !regler(d["rate"], z.dTempo, 1, 0.25f, 128) ||
        !regler(d["spread"], z.dVersatz, z.dimmer == D_CHASE ? 1 : 0, 0, 4) || !regler(d["wings"], z.dFluegel, 1, 1, 8) || !regler(c["rate"], z.fTempo, 8, 0.25f, 128) ||
        !regler(r["rotation"], z.rotation, 0, 0, 1) || !regler(r["uv"], z.uv, 0, 0, 1) || !regler(p["rate"], z.fxTempo, 4, 0.25f, 128) || !regler(p["sparkle"], z.funkeln, 0, 0, 1)) return false;
    JsonArrayConst u = c["use"];
    if (u.size() > 4) { problem = "Hoechstens vier Farben in "; return false; }
    if (u.size()) { z.nFarben = 0; for (JsonVariantConst v : u) if (!wort(v, FARBROLLE, 4, z.farben[z.nFarben++], "Unbekannte Farbe in ")) return false; }
    return true;
  }
};

// ---------- Automatik ----------
enum EnergieWahl : uint8_t { E_AUTO, E_FEST };
struct ShowWahl {                    // was man in der Oberflaeche einstellt
  uint8_t energie = E_AUTO;
  int8_t palette = -1;               // -1: selbst waehlen
  int16_t wechsel = 32;              // Schlaege bis zum naechsten Cue, 0: Cue halten
  bool strobe = true;
};

// Strobe im Takt: 1, 2, 4 oder 8 Blitze je Schlag, so schnell wie moeglich, aber hoechstens BLITZE je Sekunde.
// Mehr kann DMX mit 40 Bildern je Sekunde nicht sauber zeigen.
const float BLITZE = 12;
inline bool strobe(double schlag, double schlaegeJeSek) {
  int je = 8; while (je > 1 && je * schlaegeJeSek > BLITZE) je /= 2;
  double x = schlag * je; return x - floor(x) < 0.35;
}

class Automatik {
 public:
  // ---------- Energie auf einer Skala von 0 (ruhig) bis 1 (voll) ----------
  // Die Automatik hat ihren Wert aus Musikteil und Lautheit. Der Mensch kann ihn verschieben: Bei E_AUTO wandert der Regler danach
  // langsam zurueck, bei E_FEST bleibt er stehen.
  float energieAuto() const { return autoZeig; }
  float energieJetzt() const { return jetztWert; }
  float energieFest() const { return wahl.energie == E_FEST ? nutzer : -1; }
  void regle(float x) { nutzer = grenze(x, 0, 1); jetztWert = nutzer; seitNutzer = uhr; eiligBis = schlag + 8; }
  void folge() { wahl.energie = E_AUTO; nutzer = -1; jetztWert = autoZeig; eiligBis = schlag + 8; }
  void halteEnergie() { if (wahl.energie != E_FEST) { nutzer = jetztWert; wahl.energie = E_FEST; } }
  double tempo() const { return 1 / sekJeSchlag; }                       // Schlaege je Sekunde
  const ShowDaten *d = nullptr;
  ShowWahl wahl;
  int cue = -1, palette = 0;
  Teil teil = T_RUHIG;               // wonach gerade gewaehlt wird
  double schlag = 0;

  void starte(const ShowDaten *daten, uint32_t saat) { d = daten; zufall = saat | 1; cue = alt = -1; palette = alteFarbe = albumDa ? ALBUM : 0; festerCue = -1; einwurfBis = -1; einwurfLang = 0; }
  void waehleCue(int c) { if (d && c >= 0 && c < d->cues) { festerCue = c; } }
  void naechster() { weiter = true; }
  bool glitzert() const { return !d || cue < 0 || d->cue[cue].r[0].farbe != C_BLUE; }   // Blaulicht ohne weisse Funken
  // Kurze Szene ueber allem, zum Beispiel Feuer bei "Fire". Danach geht es normal weiter.
  void wirfEin(int c, int schlaege) { if (d && c >= 0 && c < d->cues) { if (einwurfBis < 0) vorEinwurf = cue; festerCue = c; einwurfLang = schlaege; } }
  // Farben des laufenden Albums. Mit an = false gelten wieder die Paletten der Show.
  void setzeAlbum(bool an, const Farbe *f) { albumDa = an; if (an) { for (int i = 0; i < 3; i++) album.f[i] = f[i]; album.f[3] = {1, 1, 1}; } if (wahl.palette < 0) { if (an) palette = ALBUM; else if (palette == ALBUM) palette = 0; } }
  const Palette &farben(int p) const { return p == ALBUM ? album : d->palette[p < d->paletten ? p : 0]; }
  const char *farbName() const { return palette == ALBUM ? "Album-Cover" : d ? d->palette[palette < d->paletten ? palette : 0].name : ""; }
  static const int ALBUM = 100;
  bool albumDa = false;

  // Einmal je Bild. s: fortlaufender Schlag, bpm: Tempo, q: Musikteil, energie/bass/pegel 0 bis 1
  void schritt(double s, float bpm, Teil q, bool dropJetzt, float energie, float bass, float pegel) {
    if (!d || !d->cues) return;
    double vorher = schlag; schlag = s; sekJeSchlag = 60 / grenze(bpm, 30, 240);
    if (fabs(s - vorher) > 8) { seitCue = s - 8; seitWechsel = s - 8; }    // Uhr wurde neu gestellt
    mischeEnergie(s - vorher, q, energie, bass, dropJetzt);
    quelle[1] = energie; quelle[2] = bass; quelle[3] = pegel;
    if (festerCue >= 0) { nimmCue(festerCue, einwurfLang ? 0.5f : 1); festerCue = -1; teil = q; vonHand = !einwurfLang; einwurfBis = einwurfLang ? s + einwurfLang : -1; einwurfLang = 0; return; }
    bool aufSchlag = floor(s) != floor(vorher), aufTakt = aufSchlag && ((long long)floor(s)) % 4 == 0;
    if (cue < 0) { teil = q; waehle(false); return; }
    if (einwurfBis >= 0) {
      if (s < einwurfBis && einwurfBis - s < 80 && !weiter && !(dropJetzt && q == T_DROP)) return;
      einwurfBis = -1; teil = q;
      if (wahl.wechsel == 0 && vorEinwurf >= 0) nimmCue(vorEinwurf, 1); else waehle(false);
      return;
    }
    // Pause oder Stille beruhigt immer, auch bei gehaltenem oder selbst gewaehltem Look. Danach kommt der zurueck.
    if (q == T_STILLE && teil != T_STILLE) { vorStille = wahl.wechsel == 0 || vonHand ? cue : -1; teil = q; waehle(false); return; }
    if (q != T_STILLE && teil == T_STILLE && vorStille >= 0 && aufSchlag) { teil = q; nimmCue(vorStille, 1); vorStille = -1; return; }
    if (weiter && aufSchlag) { weiter = vonHand = false; waehle(false); return; }
    if (wahl.wechsel == 0) return;                                        // Cue halten
    if (dropJetzt && q == T_DROP) { teil = q; waehle(true); return; }
    if (vonHand && s - seitCue < fmax(16, wahl.wechsel)) { teil = q; return; }   // selbst gewaehlter Look bleibt eine Weile
    vonHand = false;
    if (q != teil && q != T_DROP && (aufTakt || (aufSchlag && s < eiligBis))) { eiligBis = -1; teil = q; waehle(false); return; }
    if (q == T_DROP && teil != T_DROP && aufSchlag) { teil = q; waehle(true); return; }
    double lang = teil == T_DROP ? fmin(16, wahl.wechsel) : wahl.wechsel;
    if (aufTakt && s - seitCue >= lang - 0.5) waehle(false);
  }

  // Lampe i des Rigs berechnen
  Zustand lampe(const Fixture &f, int i, int n) const {
    if (!d || cue < 0) return Zustand();
    Zustand neu = rechne(d->cue[cue], cueSaat, palette, f, i, n);
    if (alt < 0) return neu;
    double seit = schlag - seitWechsel;
    float weich = ueber > 0 ? grenze(seit / ueber, 0, 1) : 1, licht = ueber > 0 ? grenze(seit / (ueber * 0.5f), 0, 1) : 1;
    if (weich >= 1 && licht >= 1) return neu;
    Zustand a = rechne(d->cue[alt], altSaat, alteFarbe, f, i, n);
    weich = weich * weich * (3 - 2 * weich);
    auto mix = [](float x, float y, float k) { return x + (y - x) * k; };
    neu.pan = mix(a.pan, neu.pan, weich); neu.tilt = mix(a.tilt, neu.tilt, weich); neu.rot = mix(a.rot, neu.rot, weich);
    neu.dim = mix(a.dim, neu.dim, licht); neu.uv = mix(a.uv, neu.uv, licht);
    if (f.getrennt) { if (licht < 0.5f) { neu.r = a.r; neu.g = a.g; neu.b = a.b; } return neu; }   // nie zwei Farben zugleich
    neu.r = mix(a.r, neu.r, licht); neu.g = mix(a.g, neu.g, licht); neu.b = mix(a.b, neu.b, licht);
    return neu;
  }

 private:
  float autoZeig = 0.3f, jetztWert = 0.3f, nutzer = -1; double uhr = 0, seitNutzer = 0, eiligBis = -1; Teil nutzerTeil = T_GROOVE;
  static constexpr float BLEIBT = 10, ZURUECK = 50;        // Sekunden, die der Regler stehen bleibt und dann zum Zurueckwandern braucht
  static float skala(Teil q, float e) {
    switch (q) {
      case T_STILLE: return 0;
      case T_RUHIG: return 0.05f + 0.25f * grenze(e / 0.5f, 0, 1);
      case T_GROOVE: return 0.33f + 0.3f * grenze((e - 0.3f) / 0.6f, 0, 1);
      case T_AUFBAU: return 0.66f + 0.12f * grenze(e, 0, 1);
      default: return 0.82f + 0.18f * grenze((e - 0.4f) / 0.6f, 0, 1);
    }
  }
  void mischeEnergie(double schlaege, Teil &q, float &energie, float &bass, bool &dropJetzt) {
    float dt = schlaege > 0 && schlaege < 8 ? schlaege * sekJeSchlag : 0; uhr += dt;
    autoZeig += (skala(q, energie) - autoZeig) * fminf(1, dt / 0.8f);
    float k = 0;                                           // wie stark der Mensch gilt
    if (nutzer >= 0) { float x = wahl.energie == E_FEST ? 0 : grenze((uhr - seitNutzer - BLEIBT) / ZURUECK, 0, 1); k = 1 - x * x * (3 - 2 * x); if (k <= 0) nutzer = -1; }
    jetztWert = k > 0 ? autoZeig + (nutzer - autoZeig) * k : autoZeig;
    float weg = jetztWert - autoZeig;
    if (q == T_STILLE || fabsf(weg) < 0.03f) { nutzerTeil = q == T_AUFBAU ? T_GROOVE : q; return; }
    // Etwas Spielraum an den Grenzen, sonst springt der Musikteil hin und her
    float a = nutzerTeil <= T_RUHIG ? 0.36f : 0.29f, b = nutzerTeil == T_DROP ? 0.76f : 0.82f;
    nutzerTeil = jetztWert < a ? T_RUHIG : jetztWert < b ? T_GROOVE : T_DROP;
    if (!(q == T_AUFBAU && nutzerTeil == T_GROOVE)) q = nutzerTeil;
    if (q != T_DROP) dropJetzt = false;
    energie = grenze(energie + weg * 1.2f, 0, 1); if (weg < 0) bass *= 1 + weg * 0.7f;
  }
  static constexpr float TAU = 6.2831853f;
  uint32_t zufall = 1, cueSaat = 1, altSaat = 1;
  int alt = -1, alteFarbe = 0, festerCue = -1, zuletzt[4] = {-1, -1, -1, -1}, seitFarbe = 0;
  bool weiter = false, vonHand = false;
  Palette album = {}; int vorStille = -1, vorEinwurf = -1, einwurfLang = 0; double einwurfBis = -1;
  double seitCue = 0, seitWechsel = 0; float ueber = 1, sekJeSchlag = 0.5f, quelle[4] = {0, 0.5f, 0.5f, 0.5f};

  uint32_t wuerfle() { zufall ^= zufall << 13; zufall ^= zufall >> 17; zufall ^= zufall << 5; return zufall; }
  static float streu(uint32_t a, uint32_t b) { uint32_t h = a * 2654435761u ^ b * 2246822519u; h ^= h >> 15; h *= 2654435761u; h ^= h >> 13; return (h & 0xffff) / 65536.0f; }
  static float bruch(double x) { return (float)(x - floor(x)); }

  void waehle(bool hart) {
    int t = teil, n = d->teilN[t], best = d->teil[t][0]; float top = -1;
    for (int i = 0; i < n; i++) {
      int c = d->teil[t][i]; float g = (wuerfle() & 1023) / 1024.0f;
      for (int k = 0; k < 4; k++) if (zuletzt[k] == c) g -= 2.0f / (k + 1);     // eben Gezeigtes meiden
      if (g > top || !i) { top = g; best = c; }
    }
    nimmCue(best, hart ? 0 : teil == T_RUHIG || teil == T_STILLE ? 4 : 2);
  }
  void nimmCue(int c, float dauer) {
    alt = cue; altSaat = cueSaat; alteFarbe = palette;
    cue = c; cueSaat = wuerfle(); ueber = dauer; seitCue = seitWechsel = schlag; weiter = false;
    for (int k = 3; k > 0; k--) zuletzt[k] = zuletzt[k - 1];
    zuletzt[0] = c;
    if (wahl.palette >= 0 && wahl.palette < d->paletten) palette = wahl.palette;
    else if (albumDa) palette = ALBUM;
    else if (alt < 0 || ++seitFarbe >= 3 || dauer == 0) { seitFarbe = 0; int p = wuerfle() % d->paletten; palette = p == palette ? (p + 1) % d->paletten : p; }
  }

  // Auswahl [a, b, c]: je Cue-Start einmal gewuerfelt, "nr" haelt die Regler auseinander
  float wert(const Regler &r, uint32_t saat, int nr) const {
    if (r.quelle) return r.w[0] + (r.w[1] - r.w[0]) * quelle[r.quelle];
    return r.w[r.n > 1 ? (int)(streu(saat, nr) * r.n) : 0];
  }
  // Platz in der Reihe 0 bis 1, mit Bloecken und gespiegelten Fluegeln
  static float platz(int i, int n, int bloecke, int fluegel, bool &gespiegelt) {
    i /= bloecke; n = (n + bloecke - 1) / bloecke; gespiegelt = false;
    if (fluegel > n) fluegel = n;
    int l = (n + fluegel - 1) / fluegel, w = i / l, p = i % l;
    if (w % 2) { gespiegelt = true; p = l - 1 - p; }
    return l > 1 ? (float)p / l : 0;
  }

  // Feuerwerk: Jede Lampe ist eine Rakete, auf Lichterketten je zwoelf gedachte Lampen. Erst steigt sie auf, dann platzt sie und verglueht.
  // Bewegung, Helligkeit und Farbe rechnen mit derselben Rakete, deshalb passen sie zusammen.
  static constexpr float STEIGT = 0.35f; static const int KETTE = 24, FELD = 12;
  struct Rakete { float steigt, brennt, ort; uint32_t nr, naechste; };   // steigt 0 bis 1, brennt -1 oder 0 bis 1, ort: Abstand zur Mitte
  // Motoren brauchen Zeit zum Steigen: bei schnellen Liedern dauert eine Rakete doppelt so viele Schlaege
  float steigzeit(float rate) const { while (rate * sekJeSchlag < 1.6f) rate *= 2; return rate; }
  Rakete rakete(uint32_t saat, int i, int n, float rate) const {
    bool kette = n >= KETTE; int k = kette ? i / FELD : i; if (!kette) rate = steigzeit(rate);
    double s = schlag / rate - (kette ? streu(saat, 700 + k) : n > 1 ? (float)k / n : 0); uint32_t runde = (uint32_t)(long long)floor(s); float p = bruch(s);
    auto nr = [&](uint32_t r) { return saat ^ (r * 7919u + k * 104729u); };
    Rakete a; a.nr = nr(runde); a.naechste = nr(runde + 1); a.ort = kette ? i % FELD - (3.5f + 4 * streu(a.nr, 1)) : 0;
    a.steigt = fminf(1, p / STEIGT); a.brennt = p < STEIGT ? -1 : (p - STEIGT) / (1 - STEIGT); return a;
  }
  float raketenlicht(const Rakete &a, int i, int n) const {
    float u = a.brennt;
    if (n < KETTE) {                                      // eine Lampe: leises Glimmen, Knall, Knistern
      if (u < 0) return 0.08f + 0.2f * a.steigt * a.steigt;
      float knistert = u > 0.2f && streu(a.nr, 50 + (uint32_t)(u * 24)) < 0.45f ? 0.3f : 1; return expf(-4.5f * u) * knistert;
    }
    if (u < 0) return fabsf(a.ort + 5 * (1 - a.steigt)) < 0.8f ? 0.45f : 0;   // Funke laeuft zur Mitte
    float r = 6.5f * (1 - expf(-5 * u)), x = fabsf(a.ort), d = (x - r) / 1.3f, ring = expf(-d * d);
    float glut = x < r ? 0.7f * streu(a.nr, 60 + i * 13 + (uint32_t)(u * 18)) : 0; return fminf(1, ring + glut) * expf(-2.8f * u);
  }
  static Farbe raketenfarbe(const Rakete &a) {
    static const Farbe BUNT[] = {{1, 0, 0}, {1, .55f, 0}, {0, 1, .1f}, {.1f, .2f, 1}, {1, 0, .7f}, {0, .9f, 1}, {1, .85f, .5f}};
    if (a.brennt < 0) return BUNT[1];
    Farbe x = BUNT[(int)(streu(a.nr, 2) * 7)]; float w = a.brennt < 0.1f ? 1 - a.brennt * 10 : 0; return {x.r + (1 - x.r) * w, x.g + (1 - x.g) * w, x.b + (1 - x.b) * w};
  }
  // Blaulicht: Doppelblitz links, Doppelblitz rechts, einmal je Schlag. Auf Lichterketten wechseln sich Abschnitte ab.
  float blaulicht(int i, int n) const {
    double dauer = 1; while (dauer * sekJeSchlag < 0.4) dauer *= 2; while (dauer * sekJeSchlag > 0.9) dauer /= 2;
    float p = bruch(schlag / dauer) * 2; int seite = (int)p; p -= seite;
    bool dran = n < 2 || (n >= KETTE ? i / FELD : i) % 2 == seite;
    if (!wahl.strobe) return dran ? 0.15f + 0.85f * sinf(TAU / 2 * p) : 0.15f;       // ohne Strobe: weich wie ein Drehlicht
    return dran && (p < 0.26f || (p > 0.42f && p < 0.68f)) ? 1 : 0.05f;
  }

  // Lampen mit getrennten Punkten koennen nicht mischen: eine Grundfarbe zeigen. Passen mehrere gleich gut (Weiss, Violett, Tuerkis),
  // wechseln sie sich im Takt ab, im Drop auf jedem Schlag, in ruhigen Teilen alle 16.
  Farbe einzeln(Farbe x) const {
    float v[3] = {x.r, x.g, x.b}, hell = fmaxf(v[0], fmaxf(v[1], v[2])), grau = fminf(v[0], fminf(v[1], v[2]));
    if (hell <= 0) return x;
    if (hell - grau < 0.25f * hell) grau = 0;             // fast weiss: alle drei passen
    int passt[3], n = 0;
    for (int i = 0; i < 3; i++) if (v[i] - grau >= 0.55f * (hell - grau)) passt[n++] = i;
    int dauer = teil == T_DROP ? 1 : teil == T_AUFBAU ? 2 : teil == T_GROOVE ? 4 : 16;
    long long k = (long long)floor(schlag / dauer) % n; if (k < 0) k += n;
    float w[3] = {0, 0, 0}; w[passt[k]] = hell;
    return {w[0], w[1], w[2]};
  }

  Zustand rechne(const Cue &c, uint32_t saat, int pal, const Fixture &f, int i, int n) const {
    const Recipe *r = nullptr;
    for (int k = 0; k < c.n; k++) if (c.r[k].rolle == f.rolle) r = &c.r[k];
    if (f.rolle == R_PIXEL && !r) r = &c.r[0];            // Streifen zeigen Wellen und Lauflichter der ersten Zeile
    for (int k = 0; !r && k < c.n; k++) if (c.r[k].rolle == R_ALL) r = &c.r[k];
    if (!r) r = &c.r[0];                                 // keine eigene Zeile: Farbe und Helligkeit der ersten uebernehmen
    Zustand z; bool sp;
    float reihe = n > 1 ? 2.0f * i / (n - 1) - 1 : 0;    // -1 links bis 1 rechts

    // Position
    float w = wert(r->weite, saat, 1);
    switch (r->position) {
      case P_FAN: z.pan = 90; z.tilt = 50 * w * reihe; break;            // zur Seite geneigt, aussen am staerksten
      case P_CROSS: z.pan = 90; z.tilt = -40 * w * reihe; break;
      case P_CONVERGE: z.pan = -50 * w * reihe; z.tilt = 35; break;
      case P_FLOOR: z.pan = 35 * w * reihe; z.tilt = 65; break;
      case P_CEILING: z.pan = 40 * w * reihe; z.tilt = 20; break;
      case P_WALL: z.pan = 20 * w * reihe; z.tilt = 50; break;
      case P_SCATTER: z.pan = 240 * streu(saat, 100 + i) - 120; z.tilt = 10 + 50 * w * streu(saat, 200 + i); break;
      default: break;
    }
    // Bewegung
    float gr = wert(r->groesse, saat, 2), rate = fmaxf(0.25f, wert(r->tempo, saat, 3)), dauer = rate * sekJeSchlag;
    float u = platz(i, n, (int)wert(r->bloecke, saat, 6), (int)wert(r->fluegel, saat, 5), sp);
    float vs = wert(r->versatz, saat, 4); if (r->bewegung == B_CANCAN) vs = 0;
    float p = TAU * bruch(schlag / rate - vs * u), sg = sp ? -1 : 1, ap = 90 * gr, at = 45 * gr;
    // Motoren schaffen nur begrenztes Tempo: lieber kleiner als hinterher
    float hoechstP = f.panTempo * dauer / TAU, hoechstT = f.tiltTempo * dauer / TAU;
    ap = fminf(ap, hoechstP); at = fminf(at, hoechstT);
    switch (r->bewegung) {
      case B_CIRCLE: z.pan += sg * ap * sinf(p); z.tilt += at * cosf(p); break;
      case B_FIGURE8: z.pan += sg * ap * sinf(p); z.tilt += fminf(at, hoechstT / 2) * sinf(2 * p); break;
      case B_PAN_SWEEP: z.pan += sg * ap * sinf(p); break;
      case B_TILT_SWEEP: case B_WAVE: z.tilt += at * sinf(p); break;
      case B_CANCAN: z.tilt += (i % 2 ? -1 : 1) * at * sinf(p); break;
      case B_FLY_OUT: { float x = 0.5f - 0.5f * cosf(p); z.pan = 0; z.tilt = 65 - fminf(80 * gr, 2 * hoechstT) * x; break; }
      case B_BALLYHOO: { float a = streu(saat, 300 + i) * TAU, b = 0.8f + 0.4f * streu(saat, 400 + i); double t = schlag / rate * b * TAU;
        z.pan += fminf(1.4f * ap, hoechstP / 1.2f) * (float)sin(t + a); z.tilt = 25 + fminf(at, hoechstT / 1.65f) * (float)sin(1.37 * t + 2 * a); break; }
      case B_ROCKET: { Rakete a = rakete(saat, i, n, rate); auto weich = [](float x) { x = grenze(x, 0, 1); return x * x * (3 - 2 * x); };
        float oben = weich(a.steigt) - weich((a.brennt - 0.5f) * 2), neuPan = weich((a.brennt - 0.5f) * 2), hub = fminf(100 * gr, f.tiltTempo * steigzeit(rate) * sekJeSchlag * 0.19f);
        float p0 = 40 * streu(a.nr, 3) - 20, p1 = 40 * streu(a.naechste, 3) - 20;
        z.pan = 30 * reihe + p0 + (p1 - p0) * neuPan; z.tilt = 65 - hub * oben; break; }
      default: break;
    }
    z.tilt = grenze(z.tilt, -85, 85);

    // Helligkeit
    float st = wert(r->dStaerke, saat, 7), dg = wert(r->dGroesse, saat, 8), dr = fmaxf(0.25f, wert(r->dTempo, saat, 9)), dv = wert(r->dVersatz, saat, 10);
    float du = platz(i, n, 1, (int)wert(r->dFluegel, saat, 11), sp);
    while (dr * sekJeSchlag < 1 / BLITZE) dr *= 2;
    double ds = schlag / dr - dv * du; float dp = bruch(ds);
    switch (r->dimmer) {
      case D_PULSE: st *= 1 - dg + dg * expf(-3.2f * dp); break;
      case D_CHASE: { float ab = dp < 0.5f ? dp : 1 - dp; st *= 1 - dg + dg * grenze(1.25f - 3.2f * ab, 0, 1); break; }
      case D_BUILD: st *= 1 - dg + dg * dp * dp; break;
      case D_BREATHE: st *= 1 - dg + dg * (0.5f - 0.5f * cosf(TAU * dp)); break;
      case D_SPARKLE: { double je = 2; while (je / sekJeSchlag > BLITZE) je /= 2;
        uint32_t k = (uint32_t)(long long)floor(schlag * je); st *= streu(saat + k, 500 + i) < 0.4f ? expf(-2.2f * bruch(schlag * je)) : 1 - dg; break; }
      case D_STROBE: st *= !wahl.strobe ? 0.75f : strobe(schlag, 1 / sekJeSchlag) ? 1 : 0; break;
      case D_BLACKOUT: st = 0; break;
      case D_ROCKET: st *= raketenlicht(rakete(saat, i, n, dr), i, n); break;
      case D_POLICE: st *= blaulicht(i, n); break;
      default: break;
    }
    z.dim = st;

    // Farbe
    const Farbe *fb = farben(pal).f; int nr = 0;
    double fs = schlag / fmaxf(0.25f, wert(r->fTempo, saat, 12));
    if (r->farbe == C_SPLIT) nr = i * r->nFarben / (n > 0 ? n : 1);
    if (r->farbe == C_ALTERNATE) nr = i % r->nFarben;
    if (r->farbe == C_CHASE) nr = (int)(((long long)floor(fs * r->nFarben) + i) % r->nFarben);
    if (nr < 0) nr += r->nFarben;
    Farbe x = fb[r->farben[nr % r->nFarben]];
    if (r->farbe == C_RAINBOW) { float h = 6 * bruch(fs + (n > 1 ? (float)i / n : 0)); x = {grenze(fabsf(h - 3) - 1, 0, 1), grenze(2 - fabsf(h - 2), 0, 1), grenze(2 - fabsf(h - 4), 0, 1)}; }
    if (r->farbe == C_FLICKER) {                         // Feuer: Orange mit unruhiger Helligkeit
      double t = schlag * sekJeSchlag * 7 + i * 3.7; float fl = 0.6f + 0.25f * (float)sin(t) + 0.15f * (float)sin(2.3 * t + 1);
      x = {1, 0.18f + 0.3f * fl, 0}; z.dim *= 0.45f + 0.55f * fl;
    }
    if (r->farbe == C_ROCKET) x = raketenfarbe(rakete(saat, i, n, dr));
    if (r->farbe == C_BLUE) x = {0, 0, 1};
    if (f.getrennt) x = einzeln(x);
    z.r = x.r; z.g = x.g; z.b = x.b;
    z.uv = wert(r->uv, saat, 13); z.rot = wert(r->rotation, saat, 14);
    z.fx = r->fx; z.fxSek = fmaxf(0.25f, wert(r->fxTempo, saat, 15)) * sekJeSchlag; z.funkeln = wert(r->funkeln, saat, 16);
    return z;
  }
};
