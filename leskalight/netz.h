// WLAN mit Einrichtung per Handy, Weboberflaeche und ihre Schnittstelle. Die Zugangsdaten liegen nur im Geraet.
#pragma once
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include "api.h"
#include "ausgang.h"
#include "seite.h"
#include "update.h"

const char *const EINRICHTUNG_NAME = "LeskaLight-Einrichtung";
const char *const EINRICHTUNG_PASSWORT = "leskalight";

WebServer web(80);
DNSServer dns;
String wlanName, wlanPasswort, wlanListe;
bool einrichtung = false, mdnsAn = false;
uint32_t offlineSeit = 0, neustartUm = 0;

bool online() { return WiFi.status() == WL_CONNECTED; }

String html(const String &s) {
  String r;
  for (char c : s) {
    if (c == '&') r += "&amp;"; else if (c == '<') r += "&lt;"; else if (c == '>') r += "&gt;"; else if (c == '"') r += "&quot;"; else r += c;
  }
  return r;
}

void seite(const String &inhalt) {
  web.send(200, "text/html; charset=utf-8",
    "<!DOCTYPE html><html lang=de><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><title>LeskaLight DMX</title>"
    "<style>:root{color-scheme:light dark}body{font:17px/1.5 system-ui,sans-serif;max-width:32rem;margin:2rem auto;padding:0 1rem}"
    "input,button{font:inherit;width:100%;box-sizing:border-box;padding:.7rem;margin:.3rem 0 1rem}dt{opacity:.7}dd{margin:0 0 .8rem;font-weight:600}</style>"
    "<h1>LeskaLight DMX</h1>" + inhalt + "</html>");
}

bool imEinrichtungsnetz() { return einrichtung && web.client().localIP() == WiFi.softAPIP(); }

void zeigeOberflaeche() { web.sendHeader("Cache-Control", "no-cache"); web.send_P(200, "text/html; charset=utf-8", OBERFLAECHE); }

void zeigeStart() {
  if (!imEinrichtungsnetz()) { zeigeOberflaeche(); return; }
  seite("<p>Wähle dein WLAN. Danach startet das Gerät neu.</p><form method=post action=/wlan>"
        "<label>WLAN-Name<input name=n list=l maxlength=32 required autocapitalize=none></label><datalist id=l>" + wlanListe + "</datalist>"
        "<label>Passwort<input name=p type=password maxlength=63></label><button>Speichern</button></form>"
        "<p><a href=/licht>Ohne WLAN weiter zur Lichtsteuerung</a></p>");
}

void antworte(int code, const String &json) { web.sendHeader("Cache-Control", "no-store"); web.send(code, "application/json", json); }

// Aenderungen nur von unserer eigenen Seite: Den Zusatz im Kopf duerfen fremde Webseiten nicht mitschicken.
void aendere(String (*wohin)(const String &)) {
  if (!web.hasHeader("X-LeskaLight")) { antworte(403, "{\"error\":\"Nicht erlaubt\"}"); return; }
  String meldung = wohin(web.arg("plain"));
  if (meldung.length() == 0) { antworte(200, "{}"); return; }
  JsonDocument d; d["error"] = meldung;
  String s; serializeJson(d, s); antworte(400, s);
}

void sendeLive() { JsonDocument d; liveNach(d.to<JsonObject>()); d["fwWish"] = wunsch(); String s; serializeJson(d, s); antworte(200, s); }
void sendeShow() { JsonDocument d; showNach(d.to<JsonObject>()); String s; serializeJson(d, s); antworte(200, s); }

void sendeStatus() {
  JsonDocument d;
  d["id"] = WiFi.macAddress(); d["version"] = FW_VERSION; d["build"] = FW_BUILD; d["trial"] = ungeprueft; d["paired"] = updateSchluessel().length() > 0; d["update"] = updateStatus; d["updateReady"] = updateVerfuegbar();
  d["wifi"] = online() ? WiFi.SSID() : String(); d["rssi"] = online() ? WiFi.RSSI() : 0; d["ip"] = WiFi.localIP().toString();
  d["uptime"] = millis() / 1000; d["packets"] = (uint32_t)pakete; d["heap"] = ESP.getFreeHeap();
  String s; serializeJson(d, s); antworte(200, s);
}

void koppeln() {
  if (!web.hasHeader("X-LeskaLight")) { antworte(403, "{\"error\":\"Nicht erlaubt\"}"); return; }
  String s = neuerSchluessel();
  if (!s.length()) { antworte(403, "{\"error\":\"Schon gekoppelt. Verbinde Pin 14 kurz mit GND und versuche es innerhalb einer Minute noch einmal\"}"); return; }
  antworte(200, "{\"key\":\"" + s + "\"}");
}
// Firmware kommt stueckweise an
void firmwareStueck() {
  HTTPRaw &r = web.raw();
  if (r.status == RAW_START) empfang.beginne(web.header("X-SHA256"), web.header("X-Auth"), web.clientContentLength());
  else if (r.status == RAW_WRITE) empfang.schreibe(r.buf, r.currentSize);
  else if (r.status == RAW_END) empfang.schliesse();
  else empfang.brichAb("Verbindung abgebrochen");
}
void firmwareFertig() {
  wunschBis = 0;
  if (!empfang.fertig) { JsonDocument d; d["error"] = empfang.fehler.length() ? empfang.fehler : String("Keine Datei"); String s; serializeJson(d, s); antworte(400, s); return; }
  antworte(200, "{}");
  Serial.println("Update: fertig, Neustart");
  neustartUm = millis() + 800;
}

void speichereWlan(const String &n, const String &p) {
  FlashZugriff schutz;
  Preferences d; d.begin("wlan", false); d.putString("name", n); d.putString("passwort", p); d.end();
  neustartUm = millis() + 1500;
}

void nimmWlan() {
  if (!imEinrichtungsnetz()) { web.send(403, "text/plain", "Nur im Einrichtungs-WLAN"); return; }
  String n = web.arg("n"), p = web.arg("p");
  if (n.length() == 0 || n.length() > 32 || (p.length() > 0 && p.length() < 8) || p.length() > 63) {
    seite("<p>Das Passwort muss 8 bis 63 Zeichen lang sein.</p><p><a href=/>Zurück</a></p>"); return;
  }
  speichereWlan(n, p);
  seite("<p>Gespeichert. Das Gerät startet neu und verbindet sich mit <b>" + html(n) + "</b>.</p><p>Im selben WLAN erreichst du es unter <b>http://leskalight.local</b>.</p>");
}

void starteEinrichtung() {
  if (einrichtung) return;
  einrichtung = true;
  WiFi.mode(WIFI_AP_STA);
  int n = WiFi.scanNetworks();
  wlanListe = "";
  for (int i = 0; i < n && i < 20; i++) wlanListe += "<option value=\"" + html(WiFi.SSID(i)) + "\">";
  WiFi.scanDelete();
  WiFi.softAP(EINRICHTUNG_NAME, EINRICHTUNG_PASSWORT);
  dns.start(53, "*", WiFi.softAPIP());
  if (wlanName.length()) WiFi.begin(wlanName.c_str(), wlanPasswort.c_str());   // weiter versuchen
  Serial.printf("WLAN: Einrichtung offen. Mit \"%s\" verbinden, Passwort \"%s\", dann http://%s\n", EINRICHTUNG_NAME, EINRICHTUNG_PASSWORT, WiFi.softAPIP().toString().c_str());
}

void beendeEinrichtung() {
  dns.stop(); WiFi.softAPdisconnect(true); WiFi.mode(WIFI_STA); einrichtung = false;
}

void starteNetz() {
  Preferences d; d.begin("wlan", false); wlanName = d.getString("name", ""); wlanPasswort = d.getString("passwort", ""); d.end();
  WiFi.persistent(false);
  WiFi.setHostname("leskalight");
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  offlineSeit = millis();
  if (wlanName.length()) { Serial.printf("WLAN: verbinde mit \"%s\"\n", wlanName.c_str()); WiFi.begin(wlanName.c_str(), wlanPasswort.c_str()); }
  else starteEinrichtung();
  web.on("/", HTTP_GET, zeigeStart);
  web.on("/licht", HTTP_GET, zeigeOberflaeche);
  web.on("/wlan", HTTP_POST, nimmWlan);
  web.on("/api/rig", HTTP_GET, []() { antworte(200, rigText()); });
  web.on("/api/rig", HTTP_POST, []() { aendere(speichereRig); });
  web.on("/api/status", HTTP_GET, sendeStatus);
  web.on("/api/show", HTTP_GET, sendeShow);
  web.on("/api/show", HTTP_POST, []() { aendere(speichereShow); });
  web.on("/api/show/delete", HTTP_POST, []() { aendere(loescheShow); });
  web.on("/api/show/file", HTTP_GET, []() { int p = showPlatz(web.arg("name"), false); antworte(200, p < 0 ? String(STANDARD_SHOW) : liesDatei(showPfad(p))); });
  web.on("/api/live", HTTP_GET, sendeLive);
  web.on("/api/live", HTTP_POST, []() { aendere(live); });
  web.on("/api/pair", HTTP_POST, koppeln);
  web.on("/api/update/offer", HTTP_POST, []() { aendere(nimmAngebot); });
  web.on("/api/firmware", HTTP_POST, firmwareFertig, firmwareStueck);
  static const char *KOPF[] = {"X-LeskaLight", "X-SHA256", "X-Auth"};
  web.collectHeaders(KOPF, 3);
  web.onNotFound([]() { web.sendHeader("Location", einrichtung ? "http://192.168.4.1/" : "/"); web.send(302, "text/plain", ""); });
  web.begin();
}

void pflegeNetz() {
  static bool vorher = false;
  bool jetzt = online();
  if (jetzt && !vorher) {
    Serial.printf("WLAN: verbunden, http://%s oder http://leskalight.local\n", WiFi.localIP().toString().c_str());
    if (einrichtung) beendeEinrichtung();
    if (!mdnsAn && MDNS.begin("leskalight")) { MDNS.addService("http", "tcp", 80); MDNS.addService("leskalight", "tcp", 80); MDNS.addServiceTxt("leskalight", "tcp", "version", FW_VERSION); mdnsAn = true; }
  }
  if (!jetzt && vorher) { Serial.println("WLAN: Verbindung verloren"); offlineSeit = millis(); }
  vorher = jetzt;
  if (!jetzt && !einrichtung && millis() - offlineSeit > 2 * 60 * 1000UL) starteEinrichtung();
  if (einrichtung) dns.processNextRequest();
  web.handleClient();
  if (jetzt) pflegeUdp();
  if (neustartUm && (int32_t)(millis() - neustartUm) >= 0) ESP.restart();
}
