// UDP: Fahrplan und Uhrenabgleich mit Home Assistant (Port 4210), Bilder fuer WLED-Streifen (DDP, Port 4048)
#pragma once
#include <WiFiUdp.h>
#include "api.h"

const int UDP_PORT = 4210, DDP_PORT = 4048;
WiFiUDP udpEin, udpAus;

// Ketten am selben Controller gehen zusammen in ein Paket, 13-mal je Sekunde. Das WLAN muss frei bleiben, darueber laeuft auch die Musik.
const int LED_JE_PAKET = 480;
void sendeStreifen() {
  static uint32_t zuletzt = 0; static uint8_t folge = 0; static uint8_t paket[10 + LED_JE_PAKET * 3]; static Streifen kopie[8];
  if (bildNr - zuletzt < 3) return;
  zuletzt = bildNr;
  int n; { Sperre s; n = streifenN; memcpy(kopie, streifen, sizeof(Streifen) * n); }
  uint32_t jetzt = millis(), ip = 0; int ab = 0, voll = 0;
  auto sende = [&](bool fertig) {                          // fertig: der Controller zeigt das Bild an
    if (!voll) return;
    folge = folge % 15 + 1;
    uint32_t versatz = ab * 3; uint16_t laenge = voll * 3;
    uint8_t kopf[10] = {(uint8_t)(0x40 | fertig), folge, 0x0b, 1, (uint8_t)(versatz >> 24), (uint8_t)(versatz >> 16), (uint8_t)(versatz >> 8), (uint8_t)versatz, (uint8_t)(laenge >> 8), (uint8_t)laenge};
    memcpy(paket, kopf, 10);
    if (udpAus.beginPacket(IPAddress(ip >> 24, ip >> 16 & 255, ip >> 8 & 255, ip & 255), DDP_PORT)) { udpAus.write(paket, 10 + laenge); udpAus.endPacket(); }
    voll = 0;
  };
  for (int k = 0; k < n; k++) {
    const Streifen &s = kopie[k];
    if (voll && (s.ip != ip || s.ab != ab + voll)) {
      bool spaeter = false; for (int j = k; j < n; j++) if (kopie[j].ip == ip) spaeter = true;
      sende(!spaeter);
    }
    for (int i = 0; i < s.leds; i++) {
      if (voll == LED_JE_PAKET) sende(false);
      if (!voll) { ip = s.ip; ab = s.ab + i; }
      float x = s.leds > 1 ? (float)i / (s.leds - 1) * (WLED_PUNKTE - 1) : 0; int a = x, b = a + 1 < WLED_PUNKTE ? a + 1 : a; float r = x - a;
      const Farbpunkt &p = s.p[a], &q = s.p[b]; uint8_t *z = paket + 10 + 3 * voll++;
      z[0] = p.r + (q.r - p.r) * r; z[1] = p.g + (q.g - p.g) * r; z[2] = p.b + (q.b - p.b) * r;
      float w = glitzer(s.ab + i + (s.ip & 255) * 4001, jetzt, s.funkeln) * s.hell * s.hell;
      if (w > 0) for (int c = 0; c < 3; c++) z[c] += (255 - z[c]) * w;
    }
  }
  sende(true);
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
