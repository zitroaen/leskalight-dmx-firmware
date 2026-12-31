// UDP: Fahrplan und Uhrenabgleich mit Home Assistant (Port 4210), Bilder fuer WLED-Streifen (DDP, Port 4048)
#pragma once
#include <WiFiUdp.h>
#include "api.h"

const int UDP_PORT = 4210, DDP_PORT = 4048;
WiFiUDP udpEin, udpAus;

void sendeStreifen() {
  static uint32_t zuletzt = 0; static uint8_t folge = 0; static uint8_t paket[10 + 480 * 3]; static Streifen kopie[8];
  if (bildNr - zuletzt < 2) return;                        // 20 Bilder je Sekunde reichen und schonen das WLAN
  zuletzt = bildNr;
  int n; { Sperre s; n = streifenN; memcpy(kopie, streifen, sizeof(Streifen) * n); }
  uint32_t jetzt = millis();
  for (int k = 0; k < n; k++) {
    const Streifen &s = kopie[k];
    bool fertig = true;                                    // erst der letzte Abschnitt eines Geraets loest die Anzeige aus
    for (int j = k + 1; j < n; j++) if (kopie[j].ip == s.ip) fertig = false;
    for (int start = 0; start < s.leds; start += 480) {
      int m = min(480, s.leds - start); bool letztes = fertig && start + m >= s.leds;
      folge = folge % 15 + 1;
      uint32_t versatz = (s.ab + start) * 3; uint16_t laenge = m * 3;
      uint8_t kopf[10] = {(uint8_t)(0x40 | letztes), folge, 0x0b, 1, (uint8_t)(versatz >> 24), (uint8_t)(versatz >> 16), (uint8_t)(versatz >> 8), (uint8_t)versatz, (uint8_t)(laenge >> 8), (uint8_t)laenge};
      memcpy(paket, kopf, 10);
      for (int i = 0; i < m; i++) {
        float x = s.leds > 1 ? (float)(start + i) / (s.leds - 1) * (WLED_PUNKTE - 1) : 0; int a = x, b = a + 1 < WLED_PUNKTE ? a + 1 : a; float r = x - a;
        const Farbpunkt &p = s.p[a], &q = s.p[b]; uint8_t *z = paket + 10 + 3 * i;
        z[0] = p.r + (q.r - p.r) * r; z[1] = p.g + (q.g - p.g) * r; z[2] = p.b + (q.b - p.b) * r;
        float w = glitzer(s.ab + start + i + (s.ip & 255) * 4001, jetzt, s.funkeln) * s.hell * s.hell;
        if (w > 0) for (int c = 0; c < 3; c++) z[c] += (255 - z[c]) * w;
      }
      if (udpAus.beginPacket(IPAddress(s.ip >> 24, s.ip >> 16 & 255, s.ip >> 8 & 255, s.ip & 255), DDP_PORT)) { udpAus.write(paket, 10 + laenge); udpAus.endPacket(); }
    }
  }
}

void pflegeUdp() {
  static bool offen = false; static char text[1500];
  if (!offen) { offen = udpEin.begin(UDP_PORT); return; }
  for (int i = 0; i < 4 && udpEin.parsePacket() > 0; i++) {
    double jetzt = sek();
    int n = udpEin.read(text, sizeof text - 1);
    if (n <= 0) continue;
    text[n] = 0;
    JsonDocument d;
    if (deserializeJson(d, text)) continue;
    if (d["ping"].is<uint32_t>()) {                       // Uhrenabgleich: sofort mit der eigenen Zeit antworten
      char a[64]; int m = snprintf(a, sizeof a, "{\"pong\":%u,\"ms\":%.3f}", d["ping"].as<unsigned>(), jetzt * 1000);
      udpEin.beginPacket(udpEin.remoteIP(), udpEin.remotePort()); udpEin.write((const uint8_t *)a, m); udpEin.endPacket();
      continue;
    }
    Sperre s;
    fahrplan.nimm(d.as<JsonObjectConst>(), jetzt);
  }
  sendeStreifen();
}
