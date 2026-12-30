#include "../leskalight/fahrplan.h"
int fehler = 0;
#define SOLL(x) do { if (!(x)) { printf("FEHLER Zeile %d: %s\n", __LINE__, #x); fehler++; } } while (0)
Fahrplan f;
bool gib(const char *t, double jetzt) { JsonDocument d; return !deserializeJson(d, t) && f.nimm(d.as<JsonObjectConst>(), jetzt); }
int main() {
  SOLL(!f.hatTakt(1)); SOLL(!gib("{}", 1));
  SOLL(gib("{\"play\":1,\"bpm\":120,\"beats\":[[10000,40],[10500,41],[11000,42]],\"frames\":[[9900,2,0.5,0.6,2],[10400,4,1,1,1]],\"bumps\":[[10200,\"Feuer\",8]]}", 9.5));
  SOLL(f.hatTakt(9.6)); SOLL(fabs(f.schlagBei(9.75) - 39.5) < 1e-6); SOLL(fabs(f.schlagBei(10.25) - 40.5) < 1e-6); SOLL(fabs(f.schlagBei(11.5) - 43) < 1e-6);
  SOLL(f.bildBei(10.0).teil == T_GROOVE); SOLL(f.bildBei(10.0).pegel == 1); SOLL(f.drops == 0); SOLL(f.bildBei(10.41).teil == T_DROP && f.drops == 1); f.bildBei(10.42); SOLL(f.drops == 1);
  SOLL(!f.faellig(10.1)); const Fahrplan::Einwurf *e = f.faellig(10.21); SOLL(e && !strcmp(e->cue, "Feuer") && e->schlaege == 8); SOLL(!f.faellig(10.22));
  gib("{\"play\":1,\"beats\":[[10500,41],[11000,42]],\"bumps\":[[10200,\"Feuer\",8]]}", 10.3); SOLL(!f.faellig(10.31));       // Wiederholung zaehlt nicht doppelt
  SOLL(!f.hatTakt(13.5));                                                                                                  // zu alt
  gib("{\"play\":1,\"beats\":[[10500,41],[10400,42],[11000,43]]}", 10.3); SOLL(f.ns == 1);                                     // falsche Reihenfolge
  gib("{\"play\":0}", 11); SOLL(!f.gueltig(11));
  puts(fehler ? "nicht bestanden" : "alles bestanden"); return fehler;
}
