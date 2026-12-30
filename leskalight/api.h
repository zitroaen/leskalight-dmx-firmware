// Rig speichern und laden, Live-Anweisungen annehmen. Benutzt von der Weboberflaeche und vom seriellen Monitor.
#pragma once
#include <LittleFS.h>
#include "dmx.h"
#include "mikro.h"
#include "standard_rig.h"
#include "standard_show.h"

const char *const RIG_DATEI = "/rig.json", *const RIG_NEU = "/rig.neu", *const WAHL_DATEI = "/wahl.json";
bool speicherDa = false;
uint32_t wahlSpeichernUm = 0;     // Einstellungen erst sichern, wenn drei Sekunden nichts mehr geaendert wurde

String rigText() {
  File f = speicherDa ? LittleFS.open(RIG_DATEI) : File();
  String s = f ? f.readString() : String();
  return s.length() ? s : String(STANDARD_RIG);
}

// Prueft den Text und schaltet auf das neue Rig um. Liefert eine Meldung oder einen leeren Text.
String uebernimmRig(const String &text) {
  JsonDocument d;
  if (deserializeJson(d, text)) return "Die Daten sind nicht lesbar";
  Rig *neu = new (std::nothrow) Rig();
  if (!neu) return "Zu wenig Speicher";
  char fehler[160];
  if (!liesRig(d, *neu, fehler, sizeof fehler)) { delete neu; return fehler; }
  Rig *alt;
  {
    Sperre s;
    static Zustand z[MAX_FIXTURES];
    for (int i = 0; i < neu->anzahl; i++) {              // Handwerte bleiben bei ihrer Lampe
      z[i] = Zustand();
      for (int j = 0; j < rig->anzahl; j++) if (rig->f[j].id == neu->f[i].id) z[i] = hand[j];
    }
    memcpy(hand, z, sizeof hand);
    alt = rig; rig = neu;
  }
  delete alt;
  return "";
}

String speichereRig(const String &text) {
  if (text.length() > MAX_RIG_BYTES) return "Das Rig ist zu groß";
  if (!speicherDa) return "Der Speicher im Gerät ist nicht bereit";
  String alt = rigText(), m = uebernimmRig(text);
  if (m.length()) return m;
  // Erst vollstaendig schreiben, dann umbenennen: Ein Stromausfall kostet hoechstens die letzte Aenderung
  File f = LittleFS.open(RIG_NEU, "w");
  bool gut = f && f.print(text) == text.length();
  f.close();
  if (gut && LittleFS.rename(RIG_NEU, RIG_DATEI)) return "";
  uebernimmRig(alt);
  return "Speichern hat nicht geklappt";
}

void starteRig() {
  speicherDa = LittleFS.begin(true, "/littlefs", 5, "spiffs");
  if (!speicherDa) Serial.println("Rig: Speicher nicht bereit");
  String m = uebernimmRig(rigText());
  if (m.length()) { Serial.println("Rig: " + m + ", nehme das Rig ab Werk"); uebernimmRig(STANDARD_RIG); }
}

// ---------- Einstellungen ----------
const char *const QUELLE_WAHL[] = {"auto", "mic", "tempo"}, *const ENERGIE_WAHL[] = {"calm", "auto", "full"};
int suche(const char *t, const char *const *l, int n) { for (int i = 0; i < n; i++) if (!strcmp(t, l[i])) return i; return -1; }

// Nur mit gesperrtem Schloss aufrufen
void nimmWahl(JsonObjectConst d) {
  ShowWahl &w = automatik.wahl; int i;
  if ((i = suche(d["energy"] | "", ENERGIE_WAHL, 3)) >= 0) w.energie = i;
  if ((i = suche(d["source"] | "", QUELLE_WAHL, 3)) >= 0) quelle = (Quelle)i;
  if (d["palette"].is<const char *>()) {
    w.palette = -1;
    for (int p = 0; p < showDaten->paletten; p++) if (!strcmp(showDaten->palette[p].name, d["palette"])) { w.palette = p; automatik.palette = p; }
  }
  if (d["change"].is<int>()) w.wechsel = constrain(d["change"].as<int>(), 0, 256);
  if (d["strobe"].is<bool>()) w.strobe = d["strobe"];
  if (d["lead"].is<int>()) vorlauf = constrain(d["lead"].as<int>(), -300, 300);
  if (d["master"].is<float>()) master = grenze(d["master"], 0, 1);
}
void wahlNach(JsonObject o) {
  const ShowWahl &w = automatik.wahl;
  o["energy"] = ENERGIE_WAHL[w.energie]; o["source"] = QUELLE_WAHL[quelle]; o["change"] = w.wechsel; o["strobe"] = w.strobe;
  o["palette"] = w.palette < 0 ? "" : showDaten->palette[w.palette].name; o["lead"] = vorlauf; o["master"] = master;
}
void sichereWahl() {
  if (!wahlSpeichernUm || (int32_t)(millis() - wahlSpeichernUm) < 0) return;
  wahlSpeichernUm = 0;
  if (!speicherDa) return;
  JsonDocument d;
  { Sperre s; wahlNach(d.to<JsonObject>()); d["bpm"] = takt.bpm(); d["mode"] = modus == AUS ? "off" : "auto"; }
  File f = LittleFS.open("/wahl.neu", "w");
  if (f) { serializeJson(d, f); f.close(); LittleFS.rename("/wahl.neu", WAHL_DATEI); }
}

void starteShow() {
  ShowDaten *s = new ShowDaten();
  char fehler[160] = "";
  JsonDocument d;
  if (deserializeJson(d, STANDARD_SHOW) || !ShowLeser(fehler, sizeof fehler).lies(d, *s)) Serial.printf("Show: %s\n", fehler);
  showDaten = s;
  automatik.starte(s, esp_random());
  File f = speicherDa ? LittleFS.open(WAHL_DATEI) : File();
  JsonDocument w;
  if (f && !deserializeJson(w, f)) {
    nimmWahl(w.as<JsonObjectConst>());
    if (w["bpm"].is<float>()) mitOhr([&](Takt &o) { o.setzeTempo(sek(), w["bpm"]); });
    if (!strcmp(w["mode"] | "", "off")) modus = AUS;
  }
}

/* Anweisungen: {"mode":"auto"|"test"|"off"}, {"blackout":true}, {"find":3}, {"ids":[1,2],"dim":1,"r":1,...},
   {"set":{"energy":"calm","palette":"Neon",...}}, {"cue":"Welle"}, {"next":true}, {"tap":true}, {"bpm":124}, {"free":true}, {"bump":"flash"|"strobe"|""} */
String live(const String &text) {
  JsonDocument d;
  if (deserializeJson(d, text) || !d.is<JsonObject>()) return "Die Daten sind nicht lesbar";
  double jetzt = sek();
  bool tippen = d["tap"] | false, tempo = d["bpm"].is<float>(), frei = d["free"] | false;
  if (tippen || tempo || frei) {
    mitOhr([&](Takt &o) {
      if (tippen) o.tippe(jetzt);
      if (tempo) { o.setzeTempo(jetzt, d["bpm"]); o.fest = true; }
      if (frei) o.fest = false;
    });
    wahlSpeichernUm = millis() + 3000;
  }
  Sperre s;
  if (d["blackout"].is<bool>()) blackout = d["blackout"];
  if (d["find"].is<int>()) { findeId = d["find"]; findeBis = millis() + 5000; }
  int m = suche(d["mode"] | "", MODUS_NAME, 4);
  if (m >= 0) {
    if (m == TEST) testStart = millis();
    if (m == AUS) for (Zustand &z : hand) z = Zustand();
    if (m != HAND) { modus = (Modus)m; wahlSpeichernUm = millis() + 3000; }
  }
  if (d["set"].is<JsonObjectConst>()) { nimmWahl(d["set"]); wahlSpeichernUm = millis() + 3000; }
  if (d["cue"].is<const char *>()) {
    for (int c = 0; c < showDaten->cues; c++) if (!strcmp(showDaten->cue[c].name, d["cue"])) { automatik.waehleCue(c); modus = AUTO; }
  }
  if (d["next"] | false) automatik.naechster();
  if (d["bump"].is<const char *>()) {
    blitzTaste = !strcmp(d["bump"], "flash"); strobeTaste = !strcmp(d["bump"], "strobe") && automatik.wahl.strobe;
    tasteBis = millis() + 1500;
  }
  JsonArrayConst ids = d["ids"];
  if (ids.size()) {
    if (modus != HAND) for (int i = 0; i < rig->anzahl; i++) { hand[i] = modus == AUTO ? bild[i] : Zustand(); if (master > 0.05f) hand[i].dim /= master; }   // von der laufenden Show uebernehmen
    modus = HAND;
    for (int i = 0; i < rig->anzahl; i++)
      for (JsonVariantConst id : ids) if (id.as<int>() == rig->f[i].id) nimmZustand(d.as<JsonObjectConst>(), hand[i]);
  }
  return "";
}

// Alles, was sich laufend aendert. Lampen als Liste [Nr, Dimmer, R, G, B, UV, Strobe, Rotation, Pan, Tilt], damit es klein bleibt.
void liveNach(JsonObject o) {
  Sperre s;
  double schlag = takt.schlagBei(sek());
  o["mode"] = MODUS_NAME[modus]; o["blackout"] = blackout; wahlNach(o["set"].to<JsonObject>());
  o["beat"] = schlag; o["bpm"] = takt.bpm(); o["locked"] = takt.fest; o["sure"] = takt.sicher;
  o["mic"] = mikroDa; o["music"] = mikroHoert; o["level"] = takt.pegel; o["volts"] = mikroVolt; o["loud"] = mikroLaut;
  o["cue"] = automatik.cue >= 0 ? showDaten->cue[automatik.cue].name : ""; o["part"] = TEIL_NAME[automatik.teil];
  o["energy"] = takt.energie; o["pal"] = showDaten->palette[automatik.palette].name;
  JsonArray a = o["out"].to<JsonArray>();
  auto rund = [](float x) { return lroundf(x * 100) / 100.0; };
  for (int i = 0; i < rig->anzahl; i++) {
    const Zustand &z = modus == HAND ? hand[i] : bild[i];
    JsonArray x = a.add<JsonArray>();
    x.add(rig->f[i].id);
    for (float v : {z.dim, z.r, z.g, z.b, z.uv, z.strobe, z.rot}) x.add(rund(v));
    x.add(lroundf(z.pan)); x.add(lroundf(z.tilt));
  }
}
void showNach(JsonObject o) {
  for (int c = 0; c < showDaten->cues; c++) o["cues"].add((const char *)showDaten->cue[c].name);
  JsonObject t = o["sections"].to<JsonObject>();
  for (int k = 0; k < TEILE; k++) for (int i = 0; i < showDaten->teilN[k]; i++) t[TEIL_NAME[k]].add(showDaten->teil[k][i]);
  for (int p = 0; p < showDaten->paletten; p++) {
    JsonObject x = o["palettes"].add<JsonObject>(); x["name"] = (const char *)showDaten->palette[p].name;
    for (int i = 0; i < 3; i++) { const Farbe &f = showDaten->palette[p].f[i]; char h[8]; snprintf(h, sizeof h, "#%02x%02x%02x", (int)lroundf(f.r * 255), (int)lroundf(f.g * 255), (int)lroundf(f.b * 255)); x["colors"].add(h); }
  }
}
