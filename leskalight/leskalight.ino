// LeskaLight DMX, Firmware fuer die Platine V2.0 mit WEMOS LOLIN32 V1.0.0
// Serieller Monitor: 115200 Baud, Zeilenende "Neue Zeile", "?" zeigt die Befehle.
#include "pins.h"
#include "version.h"
#include "dmx.h"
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
  Serial.println("  test         Testablauf starten (laeuft nach dem Einschalten von selbst)");
  Serial.println("  stop         Testablauf anhalten");
  Serial.println("  aus          Licht aus, Kopf in die Mitte");
  Serial.println("  rot 255      Wert setzen, 0 bis 255. Moeglich sind:");
  Serial.println("               pan panfein tilt tiltfein tempo dimmer strobe rot gruen blau weiss");
  Serial.println("  s            Status");
  Serial.println("  suche        nach einem Update sehen");
  Serial.println("  wlan weg     gespeichertes WLAN loeschen und neu einrichten");
  Serial.println("Update installieren: Pin 14 kurz mit GND verbinden");
}

void aktualisiere() {
  if (!online()) { Serial.println("Update: kein WLAN"); return; }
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
  if (b == "test") { testStart = millis(); modus = TEST; Serial.println("Testablauf laeuft"); }
  else if (b == "stop") { modus = HAND; Serial.println("Angehalten"); }
  else if (b == "aus") { modus = HAND; delay(40); grundstellung(); Serial.println("Licht aus, Kopf in die Mitte"); }
  else if (b == "suche") { if (online()) sucheUpdate(); else Serial.println("Update: kein WLAN"); }
#ifndef OHNE_WLAN
  else if (b == "wlan weg") { speichereWlan("", ""); Serial.println("WLAN geloescht, Neustart"); }
#endif
  else if (b == "s") {
    Serial.printf("Version %s, %s, %u Pakete gesendet\n", FW_VERSION, modus == TEST ? "Test laeuft" : "Handbetrieb", (unsigned)pakete);
    Serial.println("Update: " + updateStatus);
    for (int k = 1; k <= KANAELE; k++) Serial.printf("  %-9s DMX %d = %d\n", NAMEN[k], ADRESSE + k - 1, hole(k));
  } else {
    char wort[12], rest; int wert, kanal = 0;
    if (sscanf(b.c_str(), "%11s %d %c", wort, &wert, &rest) == 2 && wert >= 0 && wert <= 255) {
      for (int k = 1; k <= KANAELE; k++) if (!strcmp(wort, NAMEN[k])) kanal = k;
    }
    if (!kanal) { hilfe(); return; }
    modus = HAND; delay(40);      // laufendes Testbild noch zu Ende rechnen lassen
    setze(kanal, wert);
    Serial.printf("%s = %d (DMX-Kanal %d)\n", NAMEN[kanal], wert, ADRESSE + kanal - 1);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_UPDATE, INPUT_PULLUP);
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
    else if (zeile.length() < 40) zeile += z;
  }
#ifndef OHNE_WLAN
  pflegeNetz();
#endif
  if (pinGedrueckt()) { Serial.println("Pin 14 ausgeloest"); aktualisiere(); }
  if (online() && !ungeprueft && (int32_t)(millis() - naechsteSuche) >= 0) {
    naechsteSuche = millis() + (sucheUpdate() ? 6 * 60 * 60 * 1000UL : 10 * 60 * 1000UL);
  }
  static uint32_t naechsterTest = 0;
  if (ungeprueft && (int32_t)(millis() - naechsterTest) >= 0) { naechsterTest = millis() + 15000; pruefeSelbsttest(online()); }
  delay(5);
}
