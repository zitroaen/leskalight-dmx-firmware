#include "../leskalight/rig.h"
#include "../leskalight/standard_rig.h"
#include <string>
int fehler = 0;
#define SOLL(x) do { if (!(x)) { printf("FEHLER Zeile %d: %s\n", __LINE__, #x); fehler++; } } while (0)

Rig rig; char meldung[160];
bool lies(const std::string &t) { JsonDocument d; if (deserializeJson(d, t)) return false; return liesRig(d, rig, meldung, sizeof meldung); }
std::string ersetze(std::string t, const std::string &a, const std::string &b) { size_t p = t.find(a); SOLL(p != std::string::npos); if (p != std::string::npos) t.replace(p, a.size(), b); return t; }

int main() {
  const std::string s = STANDARD_RIG;
  SOLL(lies(s)); SOLL(rig.anzahl == 7);
  uint8_t d[513];

  // Kopf 1: rot, halbe Helligkeit, nach vorne, senkrecht
  memset(d, 77, sizeof d); d[0] = 0;
  Zustand z; z.r = 1; z.dim = 0.5f;
  rechne(rig.f[0], z, d);
  const uint8_t kopf[11] = {128, 0, 128, 0, 0, 128, 0, 255, 0, 0, 0};
  SOLL(!memcmp(d + 65, kopf, 11)); SOLL(d[64] == 77); SOLL(d[76] == 77);
  // Weiss kommt aus der weissen LED
  z.g = z.b = 1; z.dim = 1; rechne(rig.f[0], z, d);
  SOLL(d[70] == 255 && d[72] == 0 && d[73] == 0 && d[74] == 0 && d[75] == 255);
  // Winkel: 135 von 540 Grad = 0,75, umgekehrt 0,25, Versatz, Anschlag
  z.pan = 135; rechne(rig.f[0], z, d); SOLL(d[65] == 191);
  rig.f[0].panUmkehr = true; rechne(rig.f[0], z, d); SOLL(d[65] == 64 || d[65] == 63);
  rig.f[0].panVersatz = 135; rechne(rig.f[0], z, d); SOLL(d[65] == 128);
  z.tilt = 500; rechne(rig.f[0], z, d); SOLL(d[67] == 255 && d[68] == 255);
  // Dunkel heisst wirklich dunkel, auch ohne Strobe
  z.dim = 0; z.strobe = 1; rechne(rig.f[0], z, d); SOLL(d[70] == 0 && d[71] == 0 && d[75] == 0);

  // Hellball: Strobe laeuft umgekehrt (grosser Wert = langsam), Programme bleiben aus, bei Dunkelheit alles aus
  Zustand b5; b5.r = 1; b5.b = 0.5f; b5.dim = 1; b5.rot = 0.5f; rechne(rig.f[4], b5, d);
  const uint8_t ball[6] = {0, 255, 0, 128, 192, 0}; SOLL(!memcmp(d + 157, ball, 6)); SOLL(d[163] == 77);
  b5.strobe = 1; rechne(rig.f[4], b5, d); SOLL(d[157] == 128);
  b5.dim = 0; b5.rot = 0; rechne(rig.f[4], b5, d); SOLL(!d[157] && !d[158] && !d[160] && !d[161]);
  SOLL(lies(ersetze(s, "\"type\":\"hellball-3\"", "\"type\":\"diamond-dome-2\"")));

  // Dome: kein Dimmer-Kanal, Bernstein und UV, Strobe ab 10, Motor ab 128
  Zustand e; e.r = 1; e.g = 0.5f; e.dim = 1; rechne(rig.f[4], e, d);
  const uint8_t dome1[9] = {0, 0, 0, 0, 255, 0, 0, 0, 0}; SOLL(!memcmp(d + 157, dome1, 9));
  e = Zustand(); e.uv = 1; e.dim = 0.5f; e.strobe = 0.001f; e.rot = 0.001f; rechne(rig.f[4], e, d);
  const uint8_t dome2[9] = {0, 0, 0, 0, 0, 128, 10, 128, 0}; SOLL(!memcmp(d + 157, dome2, 9));
  e.strobe = e.rot = 5; rechne(rig.f[4], e, d); SOLL(d[163] == 255 && d[164] == 255);

  // LeskaLight: dimmt ueber die Farben, Strobe laeuft umgekehrt (kleiner Wert = schneller)
  Zustand k; k.r = 1; k.g = 0.5f; k.dim = 0.5f; k.rot = 1; rechne(rig.f[5], k, d);
  const uint8_t leska[8] = {128, 64, 0, 0, 0, 0, 0, 0}; SOLL(!memcmp(d + 17, leska, 8));
  k.strobe = 1; rechne(rig.f[6], k, d); SOLL(d[36] == 125);
  k = Zustand(); k.b = 1; k.dim = 1; k.fx = FX_METEOR; k.fxSek = 2.4f; k.funkeln = 0.2f; rechne(rig.f[5], k, d);
  const uint8_t meteor[8] = {0, 0, 255, 0, 51, 128, 235, 0}; SOLL(!memcmp(d + 17, meteor, 8));     // 120 Schritte zu 20 ms
  k.fx = FX_RUN_DOWN; k.fxSek = 0.6f; rechne(rig.f[5], k, d); SOLL(d[22] == 0 && d[23] == 245 && d[24] == 213);
  k.fx = FX_FIRE; rechne(rig.f[5], k, d); SOLL(d[22] == 25 && d[23] == 240 && d[24] == 0);
  k.dim = 0.2f; rechne(rig.f[5], k, d); SOLL(d[22] == 0 && d[19] == 51);                              // Feuer laesst sich nicht dimmen
  k.dim = 0; k.fx = FX_RAINBOW; rechne(rig.f[5], k, d); for (int i = 0; i < 8; i++) SOLL(d[17 + i] == 0);  // dunkel ist dunkel
  rechne(rig.f[0], k, d);                                                                             // andere Lampen kennen keine Effekte
  SOLL(!lies(ersetze(s, "\"fire\":25", "\"laser\":25"))); SOLL(!lies(ersetze(s, "\"fire\":25", "\"fire\":300"))); SOLL(lies(s));

  // Fehlerhafte Dateien
  SOLL(!lies("{}")); SOLL(!lies("[]")); SOLL(!lies("{\"format\":2,\"types\":[],\"fixtures\":[]}"));
  SOLL(lies("{\"format\":1,\"types\":[],\"fixtures\":[]}")); SOLL(rig.anzahl == 0);
  SOLL(!lies(ersetze(s, "\"address\":157", "\"address\":508"))); SOLL(strstr(meldung, "507"));
  SOLL(lies(ersetze(s, "\"address\":157", "\"address\":507")));
  SOLL(!lies(ersetze(s, "\"address\":157", "\"address\":0")));
  SOLL(!lies(ersetze(s, "\"id\":2", "\"id\":1")));
  SOLL(!lies(ersetze(s, "\"f\":\"uv\"", "\"f\":\"laser\"")));
  SOLL(!lies(ersetze(s, "\"min\":128", "\"min\":300")));
  SOLL(!lies(ersetze(s, "\"mode\":0", "\"mode\":2")));
  SOLL(!lies(ersetze(s, "\"type\":\"mover-rgbw\"", "\"type\":\"weg\"")));
  SOLL(!lies(ersetze(s, "\"id\":\"diamond-dome-2\"", "\"id\":\"mover-rgbw\"")));
  std::string viele = "{\"format\":1,\"types\":[{\"id\":\"a\",\"name\":\"a\",\"modes\":[{\"channels\":[";
  for (int i = 0; i < 33; i++) viele += i ? ",{\"f\":\"red\"}" : "{\"f\":\"red\"}";
  SOLL(!lies(viele + "]}]}],\"fixtures\":[]}"));

  // WLED und Nebel
  const std::string w = "{\"format\":1,\"types\":[{\"id\":\"w\",\"name\":\"W\",\"role\":\"pixel\",\"wled\":true},{\"id\":\"n\",\"name\":\"N\",\"role\":\"fog\",\"modes\":[{\"channels\":[{\"f\":\"fog\"}]}]}],\"fixtures\":[{\"id\":1,\"name\":\"S\",\"type\":\"w\",\"host\":\"192.168.1.60\",\"leds\":150},{\"id\":2,\"name\":\"N\",\"type\":\"n\",\"address\":200}]}";
  SOLL(lies(w)); SOLL(rig.f[0].leds == 150 && rig.f[0].ip == 0xC0A8013Cu && rig.f[0].rolle == 5 && rig.f[1].rolle == 6);
  { uint8_t q[513] = {}; Zustand v; v.dim = 1; rechne(rig.f[1], v, q); SOLL(q[200] == 0); v.nebel = 1; rechne(rig.f[1], v, q); SOLL(q[200] == 255); }
  SOLL(!lies(ersetze(w, "192.168.1.60", "wled.local"))); SOLL(!lies(ersetze(w, "150", "0")));
  SOLL(lies(w) && rig.f[0].ab == 0); SOLL(lies(ersetze(w, "\"leds\":150", "\"start\":201,\"leds\":200")) && rig.f[0].ab == 200 && rig.f[0].leds == 200); SOLL(!lies(ersetze(w, "\"leds\":150", "\"start\":0,\"leds\":200")));

  // Live-Anweisung: nur genannte Felder aendern sich, Unsinn wird begrenzt oder ignoriert
  JsonDocument j; Zustand l; l.r = 0.3f; l.b = 0.2f;
  deserializeJson(j, "{\"dim\":7,\"b\":\"rot\",\"pan\":-20}"); nimmZustand(j.as<JsonObjectConst>(), l);
  SOLL(l.dim == 1 && l.r == 0.3f && l.b == 0.2f && l.pan == -20);

  puts(fehler ? "nicht bestanden" : "alles bestanden");
  return fehler;
}
