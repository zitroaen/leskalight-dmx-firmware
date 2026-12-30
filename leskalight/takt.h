// Hoert Musik zu: Tempo, Schlag, Energie und Musikteil. Ohne Arduino-Teile, damit es sich am PC testen laesst (test/takt_test.cpp).
//
// Alle 10 ms kommt ein Block Ton. Daraus entsteht eine Kurve "wie viel Neues beginnt gerade". Aus ihr folgen
// das Tempo (Selbstaehnlichkeit) und die Lage der Schlaege. Eine Uhr laeuft im Takt mit und wird nur sanft
// nachgestellt. So liegt der naechste Schlag schon vorher fest, und das Licht muss nicht hinterherlaufen.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum Teil : uint8_t { T_STILLE, T_RUHIG, T_GROOVE, T_AUFBAU, T_DROP, TEILE };
const char *const TEIL_NAME[TEILE] = {"silence", "calm", "groove", "build", "drop"};

// Die Ergebnisse zum Weitergeben an andere Tasks
struct Stand {
  double p0 = 0, t0 = 0, bps = 2; float sicher = 0, energie = 0.4f, bass = 0, pegel = 0; Teil teil = T_STILLE; bool fest = false; uint32_t drops = 0;
  double schlagBei(double t) const { return p0 + (t - t0) * bps; }     // fortlaufende Schlagnummer, ganzzahlig = Schlag
  float bpm() const { return bps * 60; }
};

class Takt {
 public:
  Stand stand() const { Stand s; s.p0 = p0; s.t0 = t0; s.bps = bps; s.sicher = sicher; s.energie = energie; s.bass = bass; s.pegel = pegel; s.teil = teil; s.fest = fest; s.drops = drops; return s; }
  static const int N = 640;                       // 6,4 s Verlauf bei 10 ms je Block
  static constexpr float BPM_MIN = 80, BPM_MAX = 165;

  // ---- Ergebnis ----
  double schlagBei(double t) const { return p0 + (t - t0) * bps; }
  float bpm() const { return bps * 60; }
  float sicher = 0;                               // 0 bis 1, wie eindeutig das Tempo ist
  float energie = 0.4f, bass = 0, pegel = 0;      // 0 bis 1
  Teil teil = T_STILLE;
  bool fest = false;                              // Tempo wurde getippt und bleibt
  uint32_t drops = 0;

  // ---- Von Hand ----
  void setzeTempo(double t, float neu) { double s = schlagBei(t); p0 = s; t0 = t; bps = klemme(neu, 40, 220) / 60; }
  // Vier Mal im Takt tippen setzt Tempo und Schlag
  void tippe(double t) {
    if (tipps && (t - letzter > 2 || t <= letzter)) tipps = 0;
    if (!tipps) erster = t;
    letzter = t; tipps++;
    if (tipps < 4) return;
    float neu = 60 * (tipps - 1) / (t - erster);
    if (neu < 40 || neu > 220) { tipps = 0; return; }
    double s = floor(schlagBei(t) + 0.5);
    p0 = s; t0 = t; bps = neu / 60; fest = true;
  }

  // ---- Ein Block Ton, Werte -1 bis 1, Mitte 0. t ist der Zeitpunkt am Ende des Blocks in Sekunden. ----
  void block(const float *x, int n, double t) {
    if (n < 1) return;
    if (letzteZeit > 0 && t > letzteZeit && t - letzteZeit < 0.1) { if (bloecke < 500) bloecke++; schritt += ((t - letzteZeit) - schritt) / bloecke; }
    letzteZeit = t;
    // Drei Baender mit einfachen Filtern: Bass unter etwa 150 Hz, Mitten, Hoehen ueber etwa 2,5 kHz
    float fs = n / (float)schritt, a = 1 - expf(-2 * PI_F * 150 / fs), b = 1 - expf(-2 * PI_F * 2500 / fs), c = 1 - expf(-2 * PI_F * 35 / fs);
    float eb = 0, em = 0, eh = 0;
    for (int i = 0; i < n; i++) {
      gl += (x[i] - gl) * c;                      // sehr tiefes Rumpeln und Gleichanteil weg
      float s = x[i] - gl;
      l1 += (s - l1) * a; l2 += (l1 - l2) * a;
      h1 += (s - h1) * b;
      eb += l2 * l2; float m = h1 - l2; em += m * m; float h = s - h1; eh += h * h;
    }
    eb = sqrtf(eb / n); em = sqrtf(em / n); eh = sqrtf(eh / n);
    float ges = eb + em + eh;
    float neu = 1.0f * anstieg(eb, bandB) + 0.45f * anstieg(em, bandM) + 0.35f * anstieg(eh, bandH);
    if (ges < LEISE) neu = 0;
    // Zweite Kurve fuer die Lage des Schlags: zaehlt die tatsaechliche Wucht, damit eine Bassdrum mehr gilt als ein Basston dazwischen
    float qb = eb / fmaxf(bassLang, LEISE), qm = ges / fmaxf(lautLang, LEISE);
    qb = fminf(qb * qb, 1.5f); qm = fminf(qm * qm, 1.5f);
    float w = 0.5f * fmaxf(0, qb - fminf(altB[0], altB[1])) + fmaxf(0, qm - fminf(altM[0], altM[1]));
    altB[1] = altB[0]; altB[0] = qb; altM[1] = altM[0]; altM[0] = qm;
    wucht[kopf] = ges < LEISE ? 0 : w;
    kurve[kopf] = neu; kopf = (kopf + 1) % N; if (voll < N) voll++;

    // Langsame Verlaeufe fuer Energie und Musikteil
    float d = (float)schritt;
    bassLang = fmaxf(bassLang * expf(-d / 25), eb); lautLang = fmaxf(lautLang * expf(-d / 25), ges);
    bassKurz += (eb - bassKurz) * d / 0.35f; lautKurz += (ges - lautKurz) * d / 0.35f;
    float dichteJetzt = neu; dichte += (dichteJetzt - dichte) * d / 1.5f; dichteLang = fmaxf(dichteLang * expf(-d / 30), dichte);
    bassRef = fmaxf(bassRef * expf(-d / 25), bassKurz); lautRef = fmaxf(lautRef * expf(-d / 25), lautKurz);
    bass = klemme(1.25f * bassKurz / fmaxf(bassRef, LEISE), 0, 1);
    pegel = klemme(1.25f * lautKurz / fmaxf(lautRef, LEISE), 0, 1);
    float e = 0.4f * bass + 0.25f * pegel + 0.35f * klemme(dichte / fmaxf(dichteLang, 0.02f), 0, 1);
    energie += (e - energie) * d / 1.2f;
    stille = ges < LEISE ? stille + d : fmaxf(0, stille - 4 * d);
    if (++zaehler % 40 == 0) bestimme(t);
    ordneEin(t);
  }

 private:
  static constexpr float PI_F = 3.14159265f, LEISE = 0.006f;
  double p0 = 0, t0 = 0, bps = 2, letzteZeit = 0, schritt = 0.01, erster = 0, letzter = 0;
  int tipps = 0, kopf = 0, voll = 0;
  uint32_t zaehler = 0, bloecke = 20;
  float gl = 0, l1 = 0, l2 = 0, h1 = 0, kurve[N] = {}, wucht[N] = {}, glatt[N], altB[2] = {}, altM[2] = {}, acf[4 * 80 + 8];
  float bassRef = 0, lautRef = 0, bassLang = 0, bassKurz = 0, lautLang = 0, lautKurz = 0, dichte = 0, dichteLang = 0, stille = 9;
  int anderesTempo = 0;
  float kandidat = 0, andereLage = 0;
  double teilSeit = 0, bassWegSeit = -1, bassDaSeit = -1;
  struct Band { float alt = 0, mittel = 0; } bandB, bandM, bandH;

  static float klemme(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
  // Anstieg der Lautstaerke in logarithmischem Mass, dadurch unabhaengig vom Pegel
  static float anstieg(float e, Band &b) {
    b.mittel += (e - b.mittel) * 0.005f;
    float l = logf(1 + 12 * e / (b.mittel + 1e-4f)), d = l - b.alt;
    b.alt += (l - b.alt) * (l > b.alt ? 0.9f : 0.35f);
    return d > 0.12f ? d : 0;
  }

  float verlauf(float zurueck) const {            // Wert der Kurve vor "zurueck" Bloecken, dazwischen gemittelt
    int i = (int)zurueck; float r = zurueck - i;
    if (i + 1 >= voll) return 0;
    int a = (kopf - 1 - i + 2 * N) % N, b = (a - 1 + N) % N;
    return kurve[a] * (1 - r) + kurve[b] * r;
  }

  void bestimme(double t) {
    if (voll < 300 || stille > 1) { sicher *= 0.8f; return; }
    // Kurve glaetten und Mittelwert abziehen
    float mittel = 0;
    for (int i = 0; i < voll; i++) { glatt[i] = 0.25f * verlauf(i + 1) + 0.5f * verlauf(i) + (i ? 0.25f * verlauf(i - 1) : 0); mittel += glatt[i]; }
    mittel /= voll;
    float null = 1e-9f;
    for (int i = 0; i < voll; i++) { glatt[i] -= mittel; null += glatt[i] * glatt[i]; }
    // Schrittweite kann vom Soll abweichen, deshalb die Grenzen aus der gemessenen Blocklaenge
    int von = (int)floorf(60 / (BPM_MAX * schritt)), bis = (int)ceilf(60 / (BPM_MIN * schritt));
    if (von < 10) von = 10;
    if (bis > 79) bis = 79;
    int lmax = 4 * bis + 4; if (lmax > voll - 60) lmax = voll - 60;
    for (int l = 0; l <= lmax; l++) {
      if (l < von - 1 && l > 0) { acf[l] = 0; continue; }
      float s = 0; for (int i = 0; i + l < voll; i++) s += glatt[i] * glatt[i + l];
      acf[l] = s / null * voll / (voll - l);
    }
    float bester = -9, bl = 0;
    for (int l = von; l <= bis; l++) {
      float okt = log2f(60 / (l * (float)schritt) / 122), s = spitze(l, 1);
      if (2 * l + 2 <= lmax) s += 0.7f * spitze(2 * l, 1);
      if (4 * l + 3 <= lmax) s += 0.5f * spitze(4 * l, 2);
      s *= expf(-0.5f * okt * okt / (0.7f * 0.7f));
      if (!fest && fabsf(60 / (l * (float)schritt) / bpm() - 1) < 0.04f) s *= 1.12f;   // beim bisherigen Tempo bleiben, wenn es passt
      if (s > bester) { bester = s; bl = l; }
    }
    sicher += (klemme(bester / 1.3f, 0, 1) - sicher) * 0.3f;
    if (bester < 0.25f) return;
    // Genauer ueber vier Schlaege
    float p = bl;
    for (int m = 2; m <= 4; m *= 2) {
      int z = (int)lroundf(p * m), g = z; if (z + 3 > lmax) break;
      for (int l = z - 2; l <= z + 2; l++) if (acf[l] > acf[g]) g = l;
      float a = acf[g - 1], b = acf[g], c = acf[g + 1], n = a - 2 * b + c;
      p = (g + (n < -1e-6f ? klemme(0.5f * (a - c) / n, -0.5f, 0.5f) : 0)) / m;
    }
    float neu = 60 / (p * (float)schritt), alt = bpm();
    if (fabsf(neu / alt - 1) < 0.04f) { if (!fest) stelle(t, alt + (neu - alt) * 0.4f); else stelle(t, alt + (neu - alt) * 0.1f); anderesTempo = 0; }
    else if (!fest) {
      anderesTempo = fabsf(neu / fmaxf(kandidat, 1) - 1) < 0.04f ? anderesTempo + 1 : 1; kandidat = neu;
      if (anderesTempo >= (sicher < 0.3f ? 2 : 5)) { stelle(t, neu); anderesTempo = 0; andereLage = 9; }
      else return;
    } else return;
    // Lage der Schlaege im letzten Stueck: Kamm ueber die Kurve schieben
    float per = 1 / (bps * schritt), top = -1, lage = 0; const int F = 40;
    auto kamm = [&](float o) { float s = 0, g = 1; for (int k = 0; o + k * per + 2 < voll && k < 12; k++, g *= 0.9f) s += g * wuchtBei(o + k * per); return s; };
    for (int f = 0; f < F; f++) { float o = per * f / F, s = kamm(o); if (s > top) { top = s; lage = o; } }
    double jetzt = schlagBei(t - VERZUG); jetzt -= floor(jetzt);
    float bisher = 0; for (int d = -3; d <= 3; d++) { float o = jetzt * per + d; if (o >= 0) bisher = fmaxf(bisher, kamm(o)); }
    // "lage" Bloecke vor jetzt war ein Schlag. VERZUG: so spaet zeigt die Kurve ihn an.
    double soll = schlagBei(t - lage * schritt - VERZUG), fehl = soll - floor(soll + 0.5);
    if (fabs(fehl) < 0.2) { p0 -= fehl * 0.35; andereLage *= 0.5f; }
    else if ((andereLage += top / fmaxf(bisher, 1e-6f) - 0.99f) > 0.35f) { p0 -= fehl; andereLage = 0; }   // springen, wenn es laenger besser passt
  }
  static constexpr double VERZUG = 0.016;
  float wuchtBei(float z) const {                 // ueber fuenf Bloecke gemittelt
    int m = (int)lroundf(z); float s = 0;
    for (int i = m - 2; i <= m + 2; i++) if (i >= 0 && i < voll) s += wucht[(kopf - 1 - i + 2 * N) % N] * (3 - abs(i - m)) / 9.0f;
    return s;
  }
  float spitze(int l, int w) const { float m = acf[l]; for (int i = l - w; i <= l + w; i++) if (acf[i] > m) m = acf[i]; return m; }
  void stelle(double t, float neuBpm) { double s = schlagBei(t); p0 = s; t0 = t; bps = neuBpm / 60; }

  void wechsle(Teil n, double t) { if (n == teil) return; teil = n; teilSeit = t; }
  void ordneEin(double t) {
    double schlag = 1 / bps;
    bool da = bass > 0.42f;
    if (da) { if (bassDaSeit < 0) bassDaSeit = t; } else bassDaSeit = -1;
    if (stille > 2) { wechsle(T_STILLE, t); bassWegSeit = -1; return; }
    double weg = bassWegSeit < 0 ? 0 : t - bassWegSeit;
    if (da && t - bassDaSeit > 0.05) {
      if (weg > 6 * schlag && bass > 0.6f) {       // Bass war lange weg und kommt mit Wucht zurueck
        wechsle(T_DROP, t); drops++; bassWegSeit = -1;
        double s = schlagBei(t), r = floor(s + 0.5); p0 += 4 * ceil(r / 4) - r;   // hier beginnt ein neuer Takt
        return;
      }
      if (t - bassDaSeit > 2 * schlag) bassWegSeit = -1;
    } else if (!da && bassWegSeit < 0) bassWegSeit = t;
    if (teil == T_DROP && t - teilSeit < 32 * schlag && weg < 3 * schlag) return;
    if (weg > 4 * schlag) { wechsle(dichte > 0.6f * dichteLang && pegel > 0.45f ? T_AUFBAU : T_RUHIG, t); return; }
    if (t - teilSeit < 8 * schlag && teil != T_STILLE) return;
    if (weg == 0) wechsle(energie > (teil == T_GROOVE ? 0.36f : 0.45f) ? T_GROOVE : T_RUHIG, t);
  }
};
