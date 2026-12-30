// Kuenstliche Musik mit bekanntem Tempo: findet Takt das richtige Tempo, und liegen die Schlaege richtig?
#include "../leskalight/takt.h"
#include <stdio.h>
#include <stdlib.h>
#include <vector>
const int FS = 20000, B = 200;
float rausch() { return rand() / (float)RAND_MAX * 2 - 1; }
// art 0: Kick auf jedem Schlag, Hi-Hat dazwischen. 1: Rock (Kick 1+3, Snare 2+4, Achtel). 2: Kick mit Bass auf dem Offbeat und Flaechen
float ton(int art, double t, double bps, double start, float bassAn) {
  if (t < start) return 0.002f * rausch();
  double s = (t - start) * bps; int n = (int)s; double p = (s - n) / bps, h = fmod(s, 0.5) / bps; float x = 0.01f * rausch();
  auto kick = [&](double q) { return bassAn * 0.6f * (float)(exp(-q * 14) * sin(2 * M_PI * (50 * q + 6 * (1 - exp(-q * 30))))) + bassAn * 0.25f * (float)exp(-q * 250) * rausch(); };
  auto snare = [&](double q) { return 0.35f * (float)exp(-q * 18) * rausch(); };
  auto hut = [&](double q) { return 0.12f * (float)exp(-q * 60) * rausch(); };
  if (art == 0) x += kick(p) + (fmod(s, 1) >= 0.5 ? hut(h) : 0) + (n % 2 ? 0.6f * snare(p) : 0);
  if (art == 1) x += (n % 2 ? snare(p) : kick(p)) + hut(h) + (n % 4 == 2 && fmod(s, 1) >= 0.5 ? 0.7f * kick(h) : 0) + 0.12f * (float)sin(2 * M_PI * 110 * t);
  if (art == 2) x += kick(p) + (fmod(s, 1) >= 0.5 ? bassAn * 0.35f * (float)(exp(-h * 6) * sin(2 * M_PI * 65 * h)) : 0) + 0.1f * (float)(sin(2 * M_PI * 330 * t) + sin(2 * M_PI * 415 * t)) + hut(fmod(s, 0.25) / bps);
  return x;
}
int fehler = 0;
void pruefe(int art, float bpm, float abweichungRate, float laut) {
  srand(1);
  Takt *k = new Takt(); double start = 1.3, bps = bpm / 60; float buf[B]; double fsEcht = FS * abweichungRate;
  double summe = 0, max = 0; int n = 0; double gefunden = -1;
  for (long i = 0; i < (long)(40 * fsEcht / B); i++) {
    double t = 0; for (int j = 0; j < B; j++) { t = (i * B + j) / fsEcht; buf[j] = laut * ton(art, t, bps, start, 1); }
    k->block(buf, B, t + 0.001 * rausch());
    bool ok = fabsf(k->bpm() / bpm - 1) < 0.01f; if (!ok) gefunden = -1; else if (gefunden < 0) gefunden = t;
    if (t > 15) { double e = k->schlagBei(t) - (t - start) * bps; e -= floor(e + 0.5); e /= bps; summe += e; if (fabs(e) > max) max = fabs(e); n++; }
  }
  bool gut = gefunden > 0 && gefunden < 14 && max < 0.030;
  printf("%s Art %d %5.1f BPM (Rate x%.2f, Pegel %.2f): %6.2f BPM ab %4.1f s, Versatz im Mittel %+5.1f ms, hoechstens %4.1f ms, sicher %.2f\n",
         gut ? "ok    " : "FEHLER", art, bpm, abweichungRate, laut, k->bpm(), gefunden, 1000 * summe / n, 1000 * max, k->sicher);
  if (!gut) fehler++;
  delete k;
}
#define SOLL(x) do { if (!(x)) { printf("FEHLER Zeile %d: %s\n", __LINE__, #x); fehler++; } } while (0)
int main() {
  for (int a = 0; a < 3; a++) for (float b : {88.f, 100.f, 118.f, 124.f, 128.f, 140.f, 150.f}) pruefe(a, b, 1, 0.5f);
  pruefe(0, 126, 0.82f, 0.5f); pruefe(1, 126, 1.22f, 0.5f); pruefe(0, 126, 1, 0.12f); pruefe(2, 126, 1, 1.5f);

  // Ablauf: 24 s Groove, 12 s ohne Bass, dann Drop, am Ende Stille
  for (int art : {0, 2}) {
  Takt k; float buf[B]; double drop = -1; Teil vorDrop = T_STILLE; bool ruhig = false; double bps = 126 / 60.;
  for (long i = 0; i < 60 * 100; i++) {
    double t = 0; for (int j = 0; j < B; j++) { t = (i * B + j) / (double)FS; buf[j] = t > 50 ? 0.001f * rausch() : 0.5f * ton(art, t, bps, 0, t > 24 && t < 36 ? 0 : 1); }
    Teil v = k.teil; k.block(buf, B, t);
    if (t > 28 && t < 35) ruhig = ruhig || k.teil == T_AUFBAU || k.teil == T_RUHIG;
    if (k.teil == T_DROP && v != T_DROP && drop < 0) { drop = t; vorDrop = v; }
    if (fabs(t - 20) < 0.005) SOLL(k.teil == T_GROOVE);
  }
  printf("Art %d: Drop erkannt nach %.2f s (Musik: 36.00), davor Teil %s, am Ende %s, Drops %u\n", art, drop, TEIL_NAME[vorDrop], TEIL_NAME[k.teil], k.drops);
  SOLL(ruhig); SOLL(drop > 36 && drop < 36.6); SOLL(k.teil == T_STILLE); SOLL(k.drops == 1);

  }

  // Tippen
  Takt h; for (int i = 0; i < 5; i++) h.tippe(10 + i * 0.5);
  SOLL(fabsf(h.bpm() - 120) < 0.01f); SOLL(h.fest); double s = h.schlagBei(12.5); SOLL(fabs(s - floor(s + 0.5)) < 1e-6);
  puts(fehler ? "nicht bestanden" : "alles bestanden");
  return fehler;
}
