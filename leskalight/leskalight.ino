// LeskaLight DMX, Firmware fuer die Platine V2.0 mit WEMOS LOLIN32 V1.0.0
// Serieller Monitor: 115200 Baud, Zeilenende "Neue Zeile", "?" zeigt die Befehle.
#include "pins.h"
#include "version.h"
#include "dmx.h"
#include "api.h"
#include "update.h"
#ifndef OHNE_WLAN
#include "netz.h"
#else
bool online() { return false; }
#endif

SET_LOOP_TASK_STACK_SIZE(16 * 1024);   // verschluesselte Verbindungen brauchen mehr als die ueblichen 8 KB

String zeile;
uint32_t naechsteSuche = 0;

void hilfe() {
  Serial.println("\nLeskaLight DMX, Version " FW_VERSION);
  Serial.println("  auto         Show starten (laeuft nach dem Einschalten von selbst)");
  Serial.println("  test         Testablauf starten");
  Serial.println("  aus          Licht aus");
  Serial.println("  s            Status");
  Serial.println("  suche        nach einem Update sehen");
  Serial.println("  wlan weg     gespeichertes WLAN loeschen und neu einrichten");
  Serial.println("  update       Update installieren, wie Pin 14");
  Serial.println("Update installieren: Pin 14 kurz mit GND verbinden");
}

void aktualisiere() {
  if (!online()) { Serial.println("Update: kein WLAN"); return; }
  koppelnBis = (millis() + 60000) | 1;
  if (haDa()) { wunschBis = koppelnBis; Serial.println("Update: Home Assistant ist dran"); return; }
  if (sucheUpdate() && updateVerfuegbar()) installiere();
}

// Einmal ausloesen, wenn der Pin 50 ms auf LOW bleibt. Vorher muss er HIGH gewesen sein,
// damit eine dauerhafte Bruecke nicht nach jedem Neustart ausloest.
bool pinGedrueckt() {
  static bool bereit = false;
  static uint32_t seit = 0;
  uint32_t jetzt = millis();
  static bool vorher = false;
  bool tief = digitalRead(PIN_UPDATE) == LOW;
  if (tief != vorher) { vorher = tief; seit = jetzt; }
  if (jetzt - seit < 50) return false;
  if (!tief) { bereit = true; return false; }
  if (!bereit) return false;
  bereit = false;
  return true;
}

void befehl(String b) {
  b.trim(); b.toLowerCase();
  if (b.length() == 0) return;
  if (b == "test") { live("{\"mode\":\"test\"}"); Serial.println("Testablauf laeuft"); }
  else if (b == "auto") { live("{\"mode\":\"auto\"}"); Serial.println("Show laeuft"); }
  else if (b == "aus") { live("{\"mode\":\"off\"}"); Serial.println("Licht aus"); }
  else if (b.startsWith("live ")) { String m = live(b.substring(5)); Serial.println(m.length() ? m : String("ok")); }   // wie /api/live
  else if (b == "update") aktualisiere();
  else if (b == "suche") { if (online()) sucheUpdate(); else Serial.println("Update: kein WLAN"); }
#ifndef OHNE_WLAN
  else if (b == "wlan weg") { speichereWlan("", ""); Serial.println("WLAN geloescht, Neustart"); }
#endif
  else if (b == "s") {
    Serial.printf("Version %s, Modus %s, %u Pakete gesendet\n", FW_VERSION, MODUS_NAME[modus], (unsigned)pakete);
    Serial.println("Update: " + updateStatus);
    Serial.printf("Tempo %.1f, sicher %.2f, Musikteil %s, Cue %s\n", takt.bpm(), takt.sicher, TEIL_NAME[automatik.teil], automatik.cue >= 0 ? showDaten->cue[automatik.cue].name : "-");
    Serial.printf("Mikrofon %s, Ruhelage %.2f V, Lautstaerke %.3f, Speicher frei %u\n", mikroHoert ? "hoert Musik" : mikroDa ? "da, keine Musik" : "nicht gefunden", mikroVolt, mikroLaut, (unsigned)ESP.getFreeHeap());
    for (int i = 0; i < rig->anzahl; i++) {
      const Fixture &f = rig->f[i];
      Serial.printf("  Nr. %d, DMX %d:", f.id, f.adresse);
      for (int k = 0; k < f.kanaele; k++) Serial.printf(" %d", dmx[f.adresse + k]);
      Serial.println();
    }
  }
  else hilfe();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_UPDATE, INPUT_PULLUP);
  starteRig();
  starteShow();
  starteDmx();                    // zuerst das Licht, dann das Netz
  hilfe();
  starteSelbsttest();
#ifndef OHNE_WLAN
  starteNetz();
#endif
}

void loop() {
  while (Serial.available()) {
    char z = Serial.read();
    if (z == '\n' || z == '\r') { befehl(zeile); zeile = ""; }
    else if (zeile.length() < 200) zeile += z;
  }
#ifndef OHNE_WLAN
  pflegeNetz();
#endif
  if (pinGedrueckt()) { Serial.println("Pin 14 ausgeloest"); aktualisiere(); }
  if (online() && !ungeprueft && (int32_t)(millis() - naechsteSuche) >= 0) {
    naechsteSuche = millis() + (haDa() || sucheUpdate() || githubDa ? 6 * 60 * 60 * 1000UL : 10 * 60 * 1000UL);
  }
  static uint32_t naechsterTest = 0;
  if (ungeprueft && (int32_t)(millis() - naechsterTest) >= 0) { naechsterTest = millis() + 15000; pruefeSelbsttest(online()); }
  static bool mikroAn = false;
  if (!mikroAn && !ungeprueft && (online() || millis() > 30000)) { mikroAn = true; starteMikro(); }
  sichereWahl();
  delay(2);
}
