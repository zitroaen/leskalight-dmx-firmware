#include "../leskalight/show.h"
#include "../leskalight/standard_rig.h"
#include "../leskalight/standard_show.h"
#include <map>
#include <set>
#include <string>
int fehler = 0;
#define SOLL(x) do { if (!(x)) { printf("FEHLER Zeile %d: %s\n", __LINE__, #x); fehler++; } } while (0)
Rig rig; char m[200];
bool lies(const std::string &t) { JsonDocument d; if (deserializeJson(d, t)) { snprintf(m, sizeof m, "JSON"); return false; } ShowDaten *s = new ShowDaten(); bool r = ShowLeser(m, sizeof m).lies(d, *s); delete s; return r; }
std::string ersetze(std::string t, const std::string &a, const std::string &b) { size_t p = t.find(a); SOLL(p != std::string::npos); if (p != std::string::npos) t.replace(p, a.size(), b); return t; }

int main() {
  JsonDocument d; SOLL(!deserializeJson(d, STANDARD_RIG)); SOLL(liesRig(d, rig, m, sizeof m));
  static ShowDaten s; JsonDocument j; SOLL(!deserializeJson(j, STANDARD_SHOW));
  if (!ShowLeser(m, sizeof m).lies(j, s)) { printf("Show: %s\n", m); return 1; }
  printf("%d Cues, %d Paletten, ShowDaten %u Bytes, Rig %u Bytes\n", s.cues, s.paletten, (unsigned)sizeof s, (unsigned)sizeof rig);
  std::set<int> benutzt; for (int t = 0; t < TEILE; t++) for (int i = 0; i < s.teilN[t]; i++) benutzt.insert(s.teil[t][i]);
  SOLL((int)benutzt.size() == s.cues - 6); SOLL(s.woerter > 45 && s.woerter < MAX_WOERTER);

  // Zehn Minuten Automatik: Grenzen, Motortempo, Abwechslung, Wechsel auf dem Takt
  for (int lauf = 0; lauf < 6; lauf++) {
    float bpm = lauf == 0 ? 90 : lauf == 1 ? 165 : 124; Automatik a; a.starte(&s, 77 + lauf);
    if (lauf == 3 || lauf == 4) { a.halteEnergie(); a.regle(lauf == 3 ? .15f : .75f); } if (lauf == 5) a.wahl.wechsel = 0;
    std::map<int, int> oft; double seitWechsel = 0; int wechsel = 0, vorher = -1, dunkel = 0, bilder = 0; float maxP = 0, maxT = 0, vp = 0, vt = 0; double summe = 0;
    int blitze = 0, blitzeMax = 0; float vd = 0; double sekunde = 0;
    for (int i = 0; i < 40 * 600; i++) {
      double t = i / 40., b = t * bpm / 60; int phrase = (int)(b / 64) % 5; Teil q = phrase == 0 ? T_RUHIG : phrase == 3 ? T_AUFBAU : phrase == 4 ? T_DROP : T_GROOVE;
      static Teil alt = T_RUHIG; bool drop = q == T_DROP && alt != T_DROP; alt = q;
      float e = q == T_RUHIG ? 0.25f : q == T_DROP ? 0.95f : 0.6f;
      a.schritt(b, bpm, q, drop, e, e, e);
      bool neu = a.cue != vorher;
      if (neu) { wechsel++; seitWechsel = b; oft[a.cue]++; if (vorher >= 0 && !drop) SOLL(b - floor(b / 4) * 4 < 0.1); vorher = a.cue; }
      float hell = 0;
      for (int f = 0; f < rig.anzahl; f++) {
        Zustand z = a.lampe(rig.f[f], f < 4 ? f : 0, f < 4 ? 4 : 1);
        for (float x : {z.dim, z.r, z.g, z.b, z.uv, z.rot}) SOLL(x >= 0 && x <= 1.0001f);
        SOLL(fabsf(z.pan) <= 270 && fabsf(z.tilt) <= 85.1f);
        hell = fmaxf(hell, z.dim * fmaxf(z.r, fmaxf(z.g, z.b))); summe += z.dim;
        if (f == 0) {
          if (i && !neu && b - seitWechsel > 4.5) { maxP = fmaxf(maxP, fabsf(z.pan - vp) * 40); maxT = fmaxf(maxT, fabsf(z.tilt - vt) * 40); }
          vp = z.pan; vt = z.tilt; if (z.dim > 0.6f && vd < 0.1f) blitze++; vd = z.dim;
        }
      }
      if (t - sekunde >= 1) { if (blitze > blitzeMax) blitzeMax = blitze; blitze = 0; sekunde = t; }
      bilder++; if (hell < 0.05f) dunkel++;
    }
    printf("Lauf %d: %3.0f BPM, %d Wechsel, %d verschiedene Cues, dunkel %.1f %%, Helligkeit im Mittel %.2f, schnellstes Pan %.0f und Tilt %.0f Grad/s, hoechstens %d Blitze/s\n",
           lauf, bpm, wechsel, (int)oft.size(), 100. * dunkel / bilder, summe / bilder / 5, maxP, maxT, blitzeMax);
    SOLL(maxP < 300 && maxT < 240); SOLL(blitzeMax <= 13); SOLL(100. * dunkel / bilder < 6);
    if (lauf == 5) SOLL(wechsel == 1); else SOLL(wechsel > 25 && oft.size() > (lauf == 3 ? 7u : 16u));
  }
  // Von Hand gewaehlter Cue und Palette
  Automatik a; a.starte(&s, 5); a.wahl.wechsel = 0; a.wahl.palette = 2; a.schritt(0, 120, T_GROOVE, false, .5f, .5f, .5f); a.waehleCue(7); a.schritt(0.05, 120, T_GROOVE, false, .5f, .5f, .5f);
  SOLL(a.cue == 7 && a.palette == 2); a.waehleCue(99); a.schritt(0.1, 120, T_GROOVE, false, .5f, .5f, .5f); SOLL(a.cue == 7);
  a.naechster(); for (int i = 0; i < 60; i++) a.schritt(0.1 + i * 0.05, 120, T_GROOVE, false, .5f, .5f, .5f); SOLL(a.cue != 7);

  // Einwurf: kurz Feuer, danach weiter. Bei "Halten" kommt der alte Cue zurueck
  { Automatik e; e.starte(&s, 9); e.wahl.wechsel = 0; double b = 0; auto lauf = [&](double bis) { for (; b < bis; b += 0.05) e.schritt(b, 120, T_GROOVE, false, .5f, .5f, .5f); };
    e.waehleCue(8); lauf(5); SOLL(e.cue == 8); int feuer = s.wort[0].cue; e.wirfEin(feuer, 8); lauf(9); SOLL(e.cue == feuer); lauf(14); SOLL(e.cue == 8);
    e.wahl.wechsel = 32; e.wirfEin(feuer, 4); lauf(16); SOLL(e.cue == feuer); lauf(20); SOLL(e.cue != feuer); }
  // Von Hand gewaehlter Look bleibt, auch wenn der Musikteil wechselt
  { Automatik e; e.starte(&s, 9); double b = 0; for (; b < 3; b += .05) e.schritt(b, 120, T_GROOVE, false, .5f, .5f, .5f); e.waehleCue(8);
    for (; b < 30; b += .05) e.schritt(b, 120, T_RUHIG, false, .5f, .5f, .5f); SOLL(e.cue == 8); for (; b < 60; b += .05) e.schritt(b, 120, T_RUHIG, false, .5f, .5f, .5f); SOLL(e.cue != 8); }
  // Pause: sofort ganz ruhig, auch bei gehaltenem Look und voller Energie. Danach kommt der Look zurueck
  { Automatik e; e.starte(&s, 9); e.wahl.wechsel = 0; e.halteEnergie(); e.regle(1); double b = 0; auto lauf = [&](double bis, Teil q) { for (; b < bis; b += .05) e.schritt(b, 120, q, false, q ? .5f : 0, 0, 0); };
    lauf(2, T_GROOVE); e.waehleCue(9); lauf(10, T_GROOVE); SOLL(e.cue == 9); lauf(20, T_STILLE); SOLL(!strcmp(s.cue[e.cue].name, "Ruhe"));
    float vor = 0; for (; b < 200; b += .05) { e.schritt(b, 120, T_STILLE, false, 0, 0, 0); for (int f = 0; f < rig.anzahl; f++) { Zustand z = e.lampe(rig.f[f], f, 4); SOLL(z.dim > 0.02f && z.dim < 0.25f && z.rot == 0); if (!f) { if (b > 30) SOLL(fabsf(z.dim - vor) < 0.004f); vor = z.dim; } } }
    lauf(203, T_GROOVE); SOLL(e.cue == 9); }
  // Farben vom Album
  { Automatik e; e.starte(&s, 9); Farbe f[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}; e.setzeAlbum(true, f); for (int i = 0; i < 4000; i++) e.schritt(i * .05, 120, T_GROOVE, false, .5f, .5f, .5f);
    SOLL(!strcmp(e.farbName(), "Album-Cover")); e.wahl.palette = 1; e.setzeAlbum(false, f); e.wahl.palette = -1; e.palette = 100; e.setzeAlbum(false, f); SOLL(e.palette == 0); }
  // Hellball: nie zwei Punktfarben zugleich, bei keinem Look und auch nicht beim Ueberblenden. Alle drei kommen vor.
  { Fixture h; bool da = false; for (int i = 0; i < rig.anzahl; i++) if (rig.f[i].getrennt) { h = rig.f[i]; da = true; } SOLL(da); SOLL(!rig.f[0].getrennt); int farbe[3] = {0, 0, 0};
    for (int pal = 0; pal < s.paletten; pal++) { Automatik e; e.starte(&s, 21 + pal); e.wahl.palette = pal; e.wahl.wechsel = 8;
      for (double b = 0; b < 400; b += .05) { Teil q = (Teil)(1 + (int)(b / 32) % 4); e.schritt(b, 124, q, false, .6f, .6f, .6f); Zustand z = e.lampe(h, 0, 1); int n = (z.r > 0) + (z.g > 0) + (z.b > 0); SOLL(n <= 1); farbe[0] += z.r > 0; farbe[1] += z.g > 0; farbe[2] += z.b > 0; } }
    printf("Hellball rot %d gruen %d blau %d\n", farbe[0], farbe[1], farbe[2]); for (int x : farbe) SOLL(x > 2000); }
  // Glitzern: passende Menge, ohne Menge nichts
  { int an = 0, viel = 0; for (int l = 0; l < 200; l++) for (int t = 0; t < 20000; t += 50) { SOLL(glitzer(l, t, 0) == 0); an += glitzer(l, t, .3f) > 0; viel += glitzer(l, t, .7f) > 0; }
    printf("Glitzern %.1f und %.1f %%\n", an / 800., viel / 800.); SOLL(an > 2000 && an < 6000 && viel > 2 * an); }
  // Strobe: ganze Zahl je Schlag, beginnt auf dem Schlag, hoechstens 12 je Sekunde
  for (float bpm : {70, 90, 128, 165, 200}) { int n = 0; bool v = false; double bps = bpm / 60; for (double b = 0; b < 16; b += 0.001) { bool an = strobe(b, bps); n += an && !v; v = an; }
    SOLL(n % 16 == 0 && n / 16. * bps <= 12.01 && n / 16. * bps > 5.9 && strobe(3, bps)); }
  // Energie: folgt der Automatik, der Mensch verschiebt sie, sie bleibt kurz und wandert zurueck. Fest bleibt fest.
  { Automatik e; e.starte(&s, 9); double b = 0; auto lauf = [&](double sekunden, Teil q, float x) { for (double bis = b + sekunden * 2; b < bis; b += .05) e.schritt(b, 120, q, false, x, x, x); };
    lauf(10, T_RUHIG, .3f); float ruhig = e.energieAuto(); SOLL(ruhig < .3f && e.energieJetzt() == ruhig); lauf(10, T_DROP, .9f); SOLL(e.energieAuto() > .85f); lauf(10, T_GROOVE, .6f); float mitte = e.energieAuto(); SOLL(mitte > .4f && mitte < .6f);
    e.regle(.95f); SOLL(e.energieJetzt() == .95f); lauf(2, T_GROOVE, .6f); SOLL(e.teil == T_DROP); lauf(7, T_GROOVE, .6f); SOLL(fabsf(e.energieJetzt() - .95f) < .01f && fabsf(e.energieAuto() - mitte) < .01f);
    float v = e.energieJetzt(); for (int i = 0; i < 52; i++) { lauf(1, T_GROOVE, .6f); SOLL(e.energieJetzt() <= v + .001f && v - e.energieJetzt() < .03f); v = e.energieJetzt(); } SOLL(e.energieJetzt() == e.energieAuto() && e.teil == T_GROOVE);
    e.regle(.1f); lauf(2, T_GROOVE, .6f); SOLL(e.teil == T_RUHIG); e.folge(); SOLL(e.energieJetzt() == e.energieAuto()); lauf(2, T_GROOVE, .6f); SOLL(e.teil == T_GROOVE);
    e.regle(.1f); lauf(1, T_GROOVE, .6f); e.halteEnergie(); lauf(300, T_DROP, .9f); SOLL(fabsf(e.energieJetzt() - .1f) < .01f && e.teil == T_RUHIG && fabsf(e.energieFest() - .1f) < .01f); }
  // Feuerwerk und Blaulicht
  { auto finde = [&](const char *n) { int i = 0; while (strcmp(s.cue[i].name, n)) i++; return i; };
    Fixture kette = rig.f[0]; kette.rolle = R_PIXEL; kette.panTempo = kette.tiltTempo = 0;
    for (float bpm : {80, 124, 170}) {
      Automatik e; e.starte(&s, 4); e.wahl.wechsel = 0; e.schritt(0, bpm, T_GROOVE, false, .5f, .5f, .5f); e.waehleCue(finde("Feuerwerk"));
      float vp[4], vt[4], maxP = 0, maxT = 0; int hell[4] = {}, knall[4] = {}; bool v[4] = {}; long an = 0, alle = 0; std::set<int> farben; FILE *bild = bpm == 124 ? fopen("/tmp/feuerwerk.ppm", "wb") : nullptr; if (bild) fprintf(bild, "P6 96 480 255\n");
      for (int i = 0; i < 40 * 40; i++) { double b = i / 40. * bpm / 60; e.schritt(b, bpm, T_GROOVE, false, .5f, .5f, .5f);
        for (int f = 0; f < 4; f++) { Zustand z = e.lampe(rig.f[f], f, 4); if (b > 3) { maxP = fmaxf(maxP, fabsf(z.pan - vp[f]) * 40); maxT = fmaxf(maxT, fabsf(z.tilt - vt[f]) * 40); } vp[f] = z.pan; vt[f] = z.tilt;
          if (z.dim > .8f && !v[f]) { knall[f]++; SOLL(b < 3 || z.tilt < 25); farben.insert((int)(z.r * 3) * 16 + (int)(z.g * 3) * 4 + (int)(z.b * 3)); } v[f] = z.dim > .5f; hell[f] += z.dim > .5f; }
        for (int p = 0; p < 96; p++) { Zustand z = e.lampe(kette, p, 96); SOLL(z.dim >= 0 && z.dim <= 1.001f && z.r <= 1.001f); an += z.dim > .3f; alle++; if (bild && i >= 200 && i < 680) for (float c : {z.r, z.g, z.b}) fputc((int)(255 * sqrtf(grenze(c * z.dim * z.dim, 0, 1))), bild); } }
      if (bild) fclose(bild);
      printf("Feuerwerk %3.0f BPM: Raketen je Kopf %d, Pan %.0f und Tilt %.0f Grad/s, Kette an %.0f %%\n", bpm, knall[0], maxP, maxT, 100. * an / alle);
      SOLL(maxP < 200 && maxT < 240 && an * 100 / alle > 6 && an * 100 / alle < 50); for (int k : knall) SOLL(k >= 7);
      Automatik p; p.starte(&s, 4); p.wahl.wechsel = 0; p.schritt(0, bpm, T_GROOVE, false, .5f, .5f, .5f); p.waehleCue(finde("Blaulicht")); int links = 0, rechts = 0;
      for (int i = 0; i < 4000; i++) { double b = i / 40. * bpm / 60; p.schritt(b, bpm, T_GROOVE, false, .5f, .5f, .5f); if (b < 2) continue; Zustand x = p.lampe(rig.f[0], 0, 4), y = p.lampe(rig.f[1], 1, 4);
        SOLL(x.b == 1 && x.r == 0 && x.g == 0); SOLL(!(x.dim > .5f && y.dim > .5f)); links += x.dim > .5f; rechts += y.dim > .5f; SOLL(!p.glitzert()); }
      SOLL(links > 700 && rechts > 700); } }
  // Fehlerhafte Shows
  const std::string g = STANDARD_SHOW;
  SOLL(!lies("{}")); SOLL(!lies(ersetze(g, "\"Welle\",\"Kreise\"", "\"Gibtsnicht\",\"Kreise\""))); SOLL(!lies(ersetze(g, "#0020ff", "blau")));
  SOLL(!lies(ersetze(g, "\"effect\":\"wave\"", "\"effect\":\"laser\""))); SOLL(!lies(ersetze(g, "\"rate\":32", "\"rate\":0"))); SOLL(!lies(ersetze(g, "\"from\":\"energy\"", "\"from\":\"mond\"")));
  puts(fehler ? "nicht bestanden" : "alles bestanden");
  return fehler;
}
