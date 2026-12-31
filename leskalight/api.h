// Rig speichern und laden, Live-Anweisungen annehmen. Benutzt von der Weboberflaeche und vom seriellen Monitor.
#pragma once
#include <LittleFS.h>
#include "dmx.h"
#include "mikro.h"
#include "standard_rig.h"
#include "standard_show.h"

const char *const RIG_DATEI = "/rig.json", *const RIG_NEU = "/rig.neu", *const WAHL_DATEI = "/wahl.json", *const SHOWS = "/shows";
bool speicherDa = false;
uint32_t wahlSpeichernUm = 0;     // Einstellungen erst sichern, wenn drei Sekunden nichts mehr geaendert wurde

// Ganze Datei auf einmal lesen. readString() liest einzeln und wartet am Ende eine Sekunde auf weitere Zeichen.
String liesDatei(const String &pfad) {
  if (!speicherDa || !LittleFS.exists(pfad)) return "";
  File f = LittleFS.open(pfad);
  size_t n = f ? f.size() : 0;
  if (!n || n > 32000) return "";
  char *b = (char *)malloc(n + 1);
  if (!b) return "";
  n = f.read((uint8_t *)b, n); b[n] = 0;
  String s(b); free(b);
  return s;
}
String rigText() {
  String s = liesDatei(RIG_DATEI);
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
  FlashZugriff schutz;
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
const char *const QUELLE_WAHL[] = {"auto", "ma", "mic", "tempo"}, *const ENERGIE_WAHL[] = {"auto", "fixed", "calm", "full"};
int suche(const char *t, const char *const *l, int n) { for (int i = 0; i < n; i++) if (!strcmp(t, l[i])) return i; return -1; }

// Nur mit gesperrtem Schloss aufrufen
void nimmWahl(JsonObjectConst d) {
  ShowWahl &w = automatik.wahl; int i;
  // "calm" und "full" sind feste Werte. "level" allein verschiebt den Regler, bei "auto" wandert er zurueck
  if ((i = suche(d["energy"] | "", ENERGIE_WAHL, 4)) >= 0) { if (!i) automatik.folge(); else { automatik.halteEnergie(); if (i > 1) automatik.regle(i == 2 ? 0.15f : 0.9f); } }
  if (d["level"].is<float>()) automatik.regle(d["level"]);
  if ((i = suche(d["source"] | "", QUELLE_WAHL, 4)) >= 0) quelle = (Quelle)i;
  if (d["palette"].is<const char *>()) {
    w.palette = -1; if (automatik.albumDa) automatik.palette = Automatik::ALBUM;
    for (int p = 0; p < showDaten->paletten; p++) if (!strcmp(showDaten->palette[p].name, d["palette"])) { w.palette = p; automatik.palette = p; }
  }
  if (d["change"].is<int>()) w.wechsel = constrain(d["change"].as<int>(), 0, 256);
  if (d["strobe"].is<bool>()) w.strobe = d["strobe"];
  if (d["fog"].is<bool>()) nebelAuto = d["fog"];
  if (d["lead"].is<int>()) vorlauf = constrain(d["lead"].as<int>(), -300, 300);
  if (d["master"].is<float>()) master = grenze(d["master"], 0, 1);
}
void wahlNach(JsonObject o) {
  const ShowWahl &w = automatik.wahl;
  o["energy"] = ENERGIE_WAHL[w.energie]; if (w.energie == E_FEST) o["level"] = lroundf(automatik.energieFest() * 100) / 100.0; o["source"] = QUELLE_WAHL[quelle]; o["change"] = w.wechsel; o["strobe"] = w.strobe;
  o["palette"] = w.palette < 0 ? "" : showDaten->palette[w.palette].name; o["lead"] = vorlauf; o["fog"] = nebelAuto; o["show"] = (const char *)showDaten->name; o["master"] = master;
}
void sichereWahl() {
  if (!wahlSpeichernUm || (int32_t)(millis() - wahlSpeichernUm) < 0) return;
  wahlSpeichernUm = 0;
  if (!speicherDa) return;
  JsonDocument d;
  { Sperre s; wahlNach(d.to<JsonObject>()); d["bpm"] = takt.bpm(); d["mode"] = modus == AUS ? "off" : "auto"; }
  FlashZugriff schutz;
  File f = LittleFS.open("/wahl.neu", "w");
  if (f) { serializeJson(d, f); f.close(); LittleFS.rename("/wahl.neu", WAHL_DATEI); }
}

// ---------- Shows ----------
// Neue Show pruefen und darauf umschalten
String ladeShow(const String &text) {
  ShowDaten *neu = new (std::nothrow) ShowDaten();
  if (!neu) return "Zu wenig Speicher";
  char fehler[160] = "Die Show ist nicht lesbar";
  bool gut;
  { JsonDocument d; gut = !deserializeJson(d, text) && ShowLeser(fehler, sizeof fehler).lies(d, *neu); }
  if (!gut) { delete neu; return fehler; }
  ShowDaten *alt;
  { Sperre s; alt = showDaten; showDaten = neu; automatik.wahl.palette = -1; automatik.starte(neu, esp_random()); }
  delete alt;
  return "";
}
String showName(const String &text) {
  JsonDocument nur, d; nur["name"] = true;
  return deserializeJson(d, text, DeserializationOption::Filter(nur)) ? String() : String(d["name"] | "");
}
const int SHOW_PLAETZE = 5;
String showNamen[SHOW_PLAETZE];   // Namen der gespeicherten Shows, beim Start einmal gelesen
String showPfad(int i) { return String(SHOWS) + "/" + i + ".json"; }
void liesShowNamen() { for (int i = 0; i < SHOW_PLAETZE; i++) { String t = liesDatei(showPfad(i)); showNamen[i] = t.length() ? showName(t) : String(); } }
// Platz zu einem Namen, sonst ein freier (neu = true) oder -1
int showPlatz(const String &name, bool neu) {
  for (int i = 0; i < SHOW_PLAETZE; i++) if (name.length() && showNamen[i] == name) return i;
  if (neu) for (int i = 0; i < SHOW_PLAETZE; i++) if (!showNamen[i].length()) return i;
  return -1;
}
String waehleShow(const String &name) {
  if (name == "Party") return ladeShow(STANDARD_SHOW);
  int p = showPlatz(name, false);
  return p < 0 ? String("Diese Show gibt es nicht") : ladeShow(liesDatei(showPfad(p)));
}
String speichereShow(const String &text) {
  if (!speicherDa || text.length() > 20000) return "Die Show ist zu gross";
  String name = showName(text);
  if (!name.length() || name.length() > 31 || name == "Party") return "Die Show braucht einen eigenen Namen, hoechstens 31 Zeichen";
  int p = showPlatz(name, true);
  if (p < 0) return "Hoechstens fuenf eigene Shows, loesche erst eine";
  String m = ladeShow(text);
  if (m.length()) return m;
  FlashZugriff schutz;
  LittleFS.mkdir(SHOWS);
  File f = LittleFS.open("/show.neu", "w"); bool gut = f && f.print(text) == text.length(); f.close();
  wahlSpeichernUm = millis() + 3000;
  if (!gut || !LittleFS.rename("/show.neu", showPfad(p))) return "Speichern hat nicht geklappt";
  showNamen[p] = name;
  return "";
}
String loescheShow(const String &text) {
  String name = showName(text); int p = showPlatz(name, false);
  if (p < 0) return "Diese Show gibt es nicht";
  if (name == showDaten->name) ladeShow(STANDARD_SHOW);
  FlashZugriff schutz;
  LittleFS.remove(showPfad(p)); showNamen[p] = ""; wahlSpeichernUm = millis() + 3000;
  return "";
}

void starteShow() {
  liesShowNamen();
  String m = ladeShow(STANDARD_SHOW);
  if (m.length()) Serial.println("Show: " + m);
  JsonDocument w;
  if (!deserializeJson(w, liesDatei(WAHL_DATEI))) {
    const char *n = w["show"] | ""; if (*n && strcmp(n, showDaten->name)) waehleShow(n);
    nimmWahl(w.as<JsonObjectConst>());
    if (w["bpm"].is<float>()) mitOhr([&](Takt &o) { o.setzeTempo(sek(), w["bpm"]); });
    if (!strcmp(w["mode"] | "", "off")) modus = AUS;
  }
}

/* Anweisungen: {"mode":"auto"|"test"|"off"}, {"blackout":true}, {"find":3}, {"ids":[1,2],"dim":1,"r":1,...},
   {"set":{"energy":"auto"|"fixed","level":0.7,"palette":"Neon",...}}, {"cue":"Welle"}, {"next":true}, {"tap":true}, {"bpm":124}, {"free":true}, {"bump":"flash"|"strobe"|""} */
String live(const String &text) {
  JsonDocument d;
  if (deserializeJson(d, text) || !d.is<JsonObject>()) return "Die Daten sind nicht lesbar";
  if (d["show"].is<const char *>()) { String m = waehleShow(d["show"].as<const char *>()); if (m.length()) return m; wahlSpeichernUm = millis() + 3000; }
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
  if (d["scene"].is<const char *>()) {                       // kurze Szene, danach geht die Show weiter
    for (int c = 0; c < showDaten->cues; c++) if (!strcmp(showDaten->cue[c].name, d["scene"])) automatik.wirfEin(c, constrain(d["beats"] | 8, 1, 64));
  }
  if (d["next"] | false) automatik.naechster();
  if (d["bump"].is<const char *>()) {
    blitzTaste = !strcmp(d["bump"], "flash"); strobeTaste = !strcmp(d["bump"], "strobe") && automatik.wahl.strobe;
    tasteBis = millis() + constrain(d["hold"] | 1500, 50, 5000);
  }
  if (d["smoke"].is<float>() && !nebel(d["smoke"])) return "Die Nebelmaschine macht noch Pause";
  if (d["track"].is<JsonObjectConst>()) {                      // laufender Titel und Farben vom Cover
    JsonObjectConst x = d["track"]; Farbe f[3]; bool gut = x["colors"].size() == 3;
    snprintf(titel, sizeof titel, "%s", x["title"] | ""); snprintf(interpret, sizeof interpret, "%s", x["artist"] | "");
    for (int i = 0; i < 3 && gut; i++) { unsigned v; gut = sscanf(x["colors"][i] | "", "#%6x", &v) == 1; if (gut) f[i] = {(v >> 16 & 255) / 255.0f, (v >> 8 & 255) / 255.0f, (v & 255) / 255.0f}; }
    automatik.setzeAlbum(gut, f);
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

// Alles, was sich laufend aendert. Lampen als Liste [Nr, Dimmer, R, G, B, UV, Strobe, Rotation, Pan, Tilt, Effekt, Dauer, Funkeln], damit es klein bleibt.
void liveNach(JsonObject o) {
  Sperre s;
  double t = sek(), schlag = takt.schlagBei(t); float bpm = takt.bpm();
  bool ma = aktiv == Q_MA && fahrplan.hatTakt(t);
  if (ma) { schlag = fahrplan.schlagBei(t); bpm = fahrplan.bpm(); }
  o["mode"] = MODUS_NAME[modus]; o["blackout"] = blackout; wahlNach(o["set"].to<JsonObject>());
  o["beat"] = schlag; o["bpm"] = bpm; o["src"] = QUELLE_WAHL[aktiv]; o["maBeat"] = ma; o["ma"] = fahrplan.gueltig(t); o["title"] = (const char *)titel; o["artist"] = (const char *)interpret; o["locked"] = takt.fest; o["sure"] = takt.sicher;
  o["mic"] = mikroDa; o["music"] = mikroHoert; o["level"] = takt.pegel; o["volts"] = mikroVolt; o["loud"] = mikroLaut;
  o["cue"] = automatik.cue >= 0 ? showDaten->cue[automatik.cue].name : ""; o["part"] = TEIL_NAME[automatik.teil];
  o["energy"] = takt.energie; o["eAuto"] = lroundf(automatik.energieAuto() * 1000) / 1000.0; o["eNow"] = lroundf(automatik.energieJetzt() * 1000) / 1000.0; o["pal"] = automatik.farbName(); o["album"] = automatik.albumDa;
  if (automatik.albumDa) for (int i = 0; i < 3; i++) { const Farbe &f = automatik.farben(Automatik::ALBUM).f[i]; char h[8]; snprintf(h, sizeof h, "#%02x%02x%02x", (int)lroundf(f.r * 255), (int)lroundf(f.g * 255), (int)lroundf(f.b * 255)); o["cover"].add(h); }
  JsonArray a = o["out"].to<JsonArray>();
  auto rund = [](float x) { return lroundf(x * 100) / 100.0; };
  for (int i = 0; i < rig->anzahl; i++) {
    const Zustand &z = modus == HAND ? hand[i] : bild[i];
    JsonArray x = a.add<JsonArray>();
    x.add(rig->f[i].id);
    for (float v : {z.dim, z.r, z.g, z.b, z.uv, z.strobe, z.rot}) x.add(rund(v));
    x.add(lroundf(z.pan)); x.add(lroundf(z.tilt));
    if (rig->f[i].hat(F_EFFECT)) { x.add(EFFEKT_NAME[z.fx]); x.add(rund(z.fxSek)); x.add(rund(z.funkeln)); }
  }
}
void showNach(JsonObject o) {
  JsonArray l = o["shows"].to<JsonArray>(); l.add("Party");
  for (const String &n : showNamen) if (n.length()) l.add(n);
  o["name"] = (const char *)showDaten->name;
  for (int i = 0; i < showDaten->woerter; i++) { JsonArray w = o["words"].add<JsonArray>(); w.add((const char *)showDaten->wort[i].wort); w.add((const char *)showDaten->cue[showDaten->wort[i].cue].name); w.add(showDaten->wort[i].schlaege); }
  for (int c = 0; c < showDaten->cues; c++) o["cues"].add((const char *)showDaten->cue[c].name);
  JsonObject t = o["sections"].to<JsonObject>();
  for (int k = 0; k < TEILE; k++) for (int i = 0; i < showDaten->teilN[k]; i++) t[TEIL_NAME[k]].add(showDaten->teil[k][i]);
  for (int p = 0; p < showDaten->paletten; p++) {
    JsonObject x = o["palettes"].add<JsonObject>(); x["name"] = (const char *)showDaten->palette[p].name;
    for (int i = 0; i < 3; i++) { const Farbe &f = showDaten->palette[p].f[i]; char h[8]; snprintf(h, sizeof h, "#%02x%02x%02x", (int)lroundf(f.r * 255), (int)lroundf(f.g * 255), (int)lroundf(f.b * 255)); x["colors"].add(h); }
  }
}
