// WLAN mit Einrichtung per Handy und eine kleine Statusseite. Die Zugangsdaten liegen nur im Geraet.
#pragma once
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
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

void zeigeStart() {
  if (einrichtung && web.client().localIP() == WiFi.softAPIP()) {
    seite("<p>Wähle dein WLAN. Danach startet das Gerät neu.</p><form method=post action=/wlan>"
          "<label>WLAN-Name<input name=n list=l maxlength=32 required autocapitalize=none></label><datalist id=l>" + wlanListe + "</datalist>"
          "<label>Passwort<input name=p type=password maxlength=63></label><button>Speichern</button></form>");
    return;
  }
  String s = "<dl><dt>Version</dt><dd>" FW_VERSION "</dd><dt>Update</dt><dd>" + html(updateStatus) + "</dd>";
  if (updateVerfuegbar()) s += "<dt>Installieren</dt><dd>Pin 14 kurz mit GND verbinden</dd>";
  s += "<dt>WLAN</dt><dd>" + html(WiFi.SSID()) + ", " + String(WiFi.RSSI()) + " dBm</dd><dt>Läuft seit</dt><dd>" + String(millis() / 60000) + " Minuten</dd></dl>";
  seite(s);
}

void speichereWlan(const String &n, const String &p) {
  Preferences d; d.begin("wlan", false); d.putString("name", n); d.putString("passwort", p); d.end();
  neustartUm = millis() + 1500;
}

void nimmWlan() {
  if (!einrichtung || web.client().localIP() != WiFi.softAPIP()) { web.send(403, "text/plain", "Nur im Einrichtungs-WLAN"); return; }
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
  web.on("/wlan", HTTP_POST, nimmWlan);
  web.onNotFound([]() { web.sendHeader("Location", einrichtung ? "http://192.168.4.1/" : "/"); web.send(302, "text/plain", ""); });
  web.begin();
}

void pflegeNetz() {
  static bool vorher = false;
  bool jetzt = online();
  if (jetzt && !vorher) {
    Serial.printf("WLAN: verbunden, http://%s oder http://leskalight.local\n", WiFi.localIP().toString().c_str());
    if (einrichtung) beendeEinrichtung();
    if (!mdnsAn && MDNS.begin("leskalight")) { MDNS.addService("http", "tcp", 80); mdnsAn = true; }
  }
  if (!jetzt && vorher) { Serial.println("WLAN: Verbindung verloren"); offlineSeit = millis(); }
  vorher = jetzt;
  if (!jetzt && !einrichtung && millis() - offlineSeit > 2 * 60 * 1000UL) starteEinrichtung();
  if (einrichtung) dns.processNextRequest();
  web.handleClient();
  if (neustartUm && (int32_t)(millis() - neustartUm) >= 0) ESP.restart();
}
