// Mischstufe und DMX-Ausgabe. Laeuft in einer eigenen Task, damit WLAN und Webseite das Licht nicht stoeren.
#pragma once
#include "driver/uart.h"
#include "pins.h"
#include "rig.h"
#include "fahrplan.h"
#include "show.h"

const uart_port_t DMX = UART_NUM_2;
const int BREAK_US = 176;         // Pause vor jedem Paket, DMX verlangt beim Senden mindestens 92 us
const int MAB_US = 16;            // danach kurz HIGH, mindestens 12 us

enum Modus { AUS, TEST, HAND, AUTO };
const char *const MODUS_NAME[] = {"off", "test", "manual", "auto"};
enum LedMuster { LED_NORMAL, LED_UPDATE_DA, LED_UPDATE_LAEUFT };
volatile LedMuster ledMuster = LED_NORMAL;
volatile bool eingefroren = false;   // waehrend eines Updates bleibt das letzte Bild stehen
volatile uint32_t pakete = 0;
uint8_t dmx[513];                 // dmx[0] ist der Startcode 0, dmx[1] bis dmx[512] sind die Kanaele

// Alles hier wird von zwei Tasks benutzt und deshalb nur mit dem Schloss angefasst
SemaphoreHandle_t schloss = xSemaphoreCreateMutex();
struct Sperre { Sperre() { xSemaphoreTake(schloss, portMAX_DELAY); } ~Sperre() { xSemaphoreGive(schloss); } };
Rig *rig = new Rig();
Zustand hand[MAX_FIXTURES];       // Handbetrieb, gleiche Reihenfolge wie rig->f
Modus modus = AUTO;
bool blackout = false;
int findeId = 0;                  // diese Lampe blinkt weiss, alle anderen sind dunkel
uint32_t findeBis = 0, testStart = 0;
Zustand bild[MAX_FIXTURES];       // was gerade gesendet wird, fuer die Buehne in der Oberflaeche

ShowDaten *showDaten = nullptr;
Automatik automatik;
Stand takt;                       // Tempo, Schlag und Energie, zuletzt gemeldet vom Mikrofon oder vom Tippen
// Die Takterkennung rechnet zwischendurch ein paar Millisekunden. Sie hat ein eigenes Schloss, damit die DMX-Ausgabe nie auf sie wartet.
Takt *ohr = new Takt();
SemaphoreHandle_t ohrSchloss = xSemaphoreCreateMutex();
template <class F> void mitOhr(F tu) {
  xSemaphoreTake(ohrSchloss, portMAX_DELAY);
  tu(*ohr); Stand neu = ohr->stand();
  xSemaphoreGive(ohrSchloss);
  Sperre s; takt = neu;
}
Fahrplan fahrplan;                // Takt aus Music Assistant
enum Quelle : uint8_t { Q_AUTO, Q_MA, Q_MIKRO, Q_TEMPO };
Quelle quelle = Q_AUTO;
Quelle aktiv = Q_TEMPO;           // was gerade wirklich den Takt gibt
bool mikroHoert = false;          // Mikrofon liefert Musik
// Solange der ADC fuers Mikrofon laeuft, stuerzt der ESP32 beim Loeschen im Flash ab. Deshalb pausiert das Mikrofon bei jedem Schreiben.
volatile int mikroPause = 0; volatile bool mikroMisst = false;
struct FlashZugriff { FlashZugriff() { mikroPause = mikroPause + 1; while (mikroMisst) delay(2); } ~FlashZugriff() { mikroPause = mikroPause - 1; } };
float master = 1;                 // Helligkeit fuer alles
int vorlauf = 40;                 // Millisekunden, so viel frueher kommt das Licht
bool blitzTaste = false, strobeTaste = false;
uint32_t tasteBis = 0;            // Taste laeuft von selbst ab, falls das Handy die Verbindung verliert
uint32_t nebelBis = 0, nebelAb = 0;   // Nebel laeuft bis, naechster Stoss fruehestens ab
bool nebelAuto = false;           // Nebel beim Drop
char titel[64] = "", interpret[64] = "";
struct Farbpunkt { uint8_t r, g, b; };
const int WLED_PUNKTE = 24;       // so viele gedachte Lampen je Streifen, dazwischen wird gemischt
struct Streifen { uint32_t ip; int leds, ab; float funkeln, hell; Farbpunkt p[WLED_PUNKTE]; };
Streifen streifen[8]; int streifenN = 0; volatile uint32_t bildNr = 0;
double sek() { return esp_timer_get_time() / 1e6; }

// Testablauf fuer alle Lampen: Farben, Helligkeit, Drehen, Welle, Kreis. i von n ist der Platz in der Reihe.
const uint16_t DAUER[] = {3000, 2000, 2000, 2000, 2000, 5000, 10000, 10000, 15000};
const int SCHRITTE = sizeof DAUER / sizeof DAUER[0];

Zustand testBild(uint32_t t, int i, int n) {
  uint32_t gesamt = 0;
  for (int s = 0; s < SCHRITTE; s++) gesamt += DAUER[s];
  t %= gesamt;
  int s = 0;
  while (t >= DAUER[s]) t -= DAUER[s++];

  Zustand z;
  float x = (float)t / DAUER[s], huelle = sinf(PI * x), versatz = n > 1 ? (float)i / n : 0;   // huelle: beginnt und endet in der Mitte
  z.dim = s > 0 ? 0.7f : 0;
  switch (s) {
    case 1: z.r = 1; break;
    case 2: z.g = 1; break;
    case 3: z.b = 1; break;
    case 4: z.r = z.g = z.b = 1; break;
    case 5: z.r = z.g = z.b = 1; z.dim = huelle; break;
    case 6: z.b = 1; z.pan = 90 * sinf(2 * PI * x); break;
    case 7: z.g = 1; z.tilt = 35 * huelle * sinf(2 * PI * (2 * x - versatz)); z.rot = 0.3f; break;
    case 8: {
      float p = 2 * PI * (3 * x - versatz);
      z.pan = 60 * huelle * sinf(p); z.tilt = 30 * huelle * cosf(p); z.rot = 0.6f;
      z.r = 0.5f + 0.5f * sinf(p); z.g = 0.5f + 0.5f * sinf(p + 2.1f); z.b = 0.5f + 0.5f * sinf(p + 4.2f);
      break;
    }
  }
  return z;
}

// Ohne Musik vom Mikrofon laeuft die Show nach dem eingestellten Tempo mit einem gedachten Aufbau aus 128 Schlaegen
Teil gedachterTeil(double schlag, float &energie) {
  double p = schlag - 128 * floor(schlag / 128);
  if (p < 32) { energie = 0.35f; return T_RUHIG; }
  if (p < 80) { energie = 0.6f; return T_GROOVE; }
  if (p < 88) { energie = 0.5f + (p - 80) / 20; return T_AUFBAU; }
  if (p < 104) { energie = 1; return T_DROP; }
  energie = 0.7f; return T_GROOVE;
}

// Ein Stoss Nebel, hoechstens fuenf Sekunden, danach mindestens dreissig Sekunden Pause
bool nebel(float sekunden) {
  uint32_t t = millis();
  if ((int32_t)(t - nebelAb) < 0) return false;
  uint32_t ms = grenze(sekunden, 0.5f, 5) * 1000;
  nebelBis = t + ms; nebelAb = t + ms + 30000;
  return true;
}

void rechneShow() {
  static uint32_t drops = 0; static Teil vorher = T_STILLE;
  double t = sek() + vorlauf / 1000.0, schlag = takt.schlagBei(t);
  static uint32_t maDrops = 0;
  if ((quelle == Q_AUTO || quelle == Q_MA) && fahrplan.gueltig(t)) {
    aktiv = Q_MA;
    float bpm = takt.bpm();
    if (fahrplan.hatTakt(t)) { schlag = fahrplan.schlagBei(t); bpm = fahrplan.bpm(); }   // sonst Takt vom Mikrofon oder vom Tippen
    Fahrplan::Bild b = fahrplan.bildBei(t);
    if (fahrplan.drops != maDrops && nebelAuto) nebel(3);
    automatik.schritt(schlag, bpm, b.teil, fahrplan.drops != maDrops, b.energie, b.bass, b.pegel);
    maDrops = fahrplan.drops;
    if (const Fahrplan::Einwurf *e = fahrplan.faellig(t))
      for (int c = 0; c < showDaten->cues; c++) if (!strcmp(showDaten->cue[c].name, e->cue)) automatik.wirfEin(c, e->schlaege);
  } else if (quelle == Q_MIKRO || (quelle == Q_AUTO && mikroHoert)) {
    aktiv = Q_MIKRO;
    if (takt.drops != drops && nebelAuto) nebel(3);
    automatik.schritt(schlag, takt.bpm(), takt.teil, takt.drops != drops, takt.energie, takt.bass, takt.pegel);
  } else {
    aktiv = Q_TEMPO;
    float e; Teil q = gedachterTeil(schlag, e);
    automatik.schritt(schlag, takt.bpm(), q, q == T_DROP && vorher != T_DROP, e, e, e);
    vorher = q;
  }
  drops = takt.drops;
}

// Ein WLED-Streifen ist eine Reihe gedachter Lampen. Bei Handbetrieb, Tasten und "Finden" leuchtet er einfarbig.
void maleStreifen(const Fixture &f, const Zustand &z, int nr, int n) {
  if (streifenN >= 8) return;
  Streifen &s = streifen[streifenN++]; s.ip = f.ip; s.leds = f.leds; s.ab = f.ab; s.hell = 0;
  bool show = modus == AUTO && !findeId && !blitzTaste && !strobeTaste && !blackout;
  // Je lebhafter die Musik, desto mehr einzelne LEDs glitzern
  s.funkeln = !show ? z.funkeln : !automatik.glitzert() ? 0 : fmaxf(z.funkeln, automatik.teil == T_DROP ? 0.7f : automatik.teil == T_AUFBAU ? 0.45f : automatik.teil == T_GROOVE ? 0.3f : 0.12f);
  for (int p = 0; p < WLED_PUNKTE; p++) {
    Zustand x = z;
    if (show) { x = automatik.lampe(f, nr * WLED_PUNKTE + p, n * WLED_PUNKTE); x.dim *= master; }
    auto ton = [&](float v) { v = grenze(v * x.dim, 0, 1); return (uint8_t)(v * v * 255 + 0.5f); };   // quadratisch, sonst wirken dunkle Werte zu hell
    s.p[p] = {ton(x.r), ton(x.g), ton(x.b)}; s.hell = fmaxf(s.hell, grenze(x.dim, 0, 1));
  }
}

// Mischstufe: unten Automatik, Test oder Handbetrieb, darueber die Tasten, "Finden" und Master, ganz oben Blackout
void mische(uint32_t t) {
  Sperre s;
  if (modus == AUTO) rechneShow();
  if ((int32_t)(t - tasteBis) >= 0) blitzTaste = strobeTaste = false;
  int anzahl[ROLLEN] = {}, platz[ROLLEN] = {};
  for (int i = 0; i < rig->anzahl; i++) anzahl[rig->f[i].rolle]++;
  if (findeId && (int32_t)(t - findeBis) >= 0) findeId = 0;
  memset(dmx + 1, 0, 512);
  streifenN = 0;
  bool nebelAn = (int32_t)(t - nebelBis) < 0;
  for (int i = 0; i < rig->anzahl; i++) {
    const Fixture &f = rig->f[i];
    int nr = platz[f.rolle]++;
    Zustand z = modus == TEST ? testBild(t - testStart, i, rig->anzahl) : modus == AUTO ? automatik.lampe(f, nr, anzahl[f.rolle]) : hand[i];
    if (modus == AUS) z.dim = z.rot = 0;
    if (blitzTaste || strobeTaste) {
      z.dim = blitzTaste || (modus == AUTO ? strobe(automatik.schlag, automatik.tempo()) : strobe(takt.schlagBei(sek()), takt.bps)) ? 1 : 0;
      z.r = z.g = z.b = 1; z.fx = FX_NONE; z.funkeln = 0;
    }
    z.dim *= master;
    if (findeId) {
      z.dim = f.id == findeId && t % 500 < 250 ? 1 : 0;
      z.r = z.g = z.b = 1; z.uv = z.strobe = z.funkeln = 0; z.fx = FX_NONE;
    }
    if (blackout) z.dim = 0;
    z.nebel = nebelAn && f.hat(F_FOG) ? 1 : 0;
    bild[i] = z;
    if (f.leds) maleStreifen(f, z, nr, anzahl[f.rolle]); else rechne(f, z, dmx);
  }
}

void zeigeLed(uint32_t t) {
  bool an = false;
  switch (ledMuster) {
    case LED_NORMAL: an = t % 1000 < 500; break;                                       // ruhiges Blinken
    case LED_UPDATE_DA: t %= 1500; an = t < 100 || (t >= 250 && t < 350); break;       // zweimal kurz
    case LED_UPDATE_LAEUFT: an = t % 160 < 80; break;                                  // schnell
  }
  digitalWrite(PIN_LED, an ? LOW : HIGH);
}

void ruhepegel(bool hoch) { uart_set_line_inverse(DMX, hoch ? UART_SIGNAL_INV_DISABLE : UART_SIGNAL_TXD_INV); }

void dmxTask(void *) {
  TickType_t takt = xTaskGetTickCount();
  for (;;) {
    if (!eingefroren) mische(millis());
    zeigeLed(millis());
    if (uart_wait_tx_done(DMX, pdMS_TO_TICKS(100)) == ESP_OK) {
      ruhepegel(false); delayMicroseconds(BREAK_US);
      ruhepegel(true);  delayMicroseconds(MAB_US);
      uart_write_bytes(DMX, dmx, sizeof dmx);
      pakete = pakete + 1; bildNr = bildNr + 1;
    }
    if (xTaskDelayUntil(&takt, pdMS_TO_TICKS(25)) == pdFALSE) { takt = xTaskGetTickCount(); vTaskDelay(1); }
  }
}

void starteDmx() {
  uart_config_t c = {};
  c.baud_rate = 250000;
  c.data_bits = UART_DATA_8_BITS;
  c.parity = UART_PARITY_DISABLE;
  c.stop_bits = UART_STOP_BITS_2;
  c.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
  ESP_ERROR_CHECK(uart_driver_install(DMX, 256, 1100, 0, NULL, 0));
  ESP_ERROR_CHECK(uart_param_config(DMX, &c));
  ESP_ERROR_CHECK(uart_set_pin(DMX, PIN_DMX_TX, PIN_DMX_RX, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
  digitalWrite(PIN_LED, HIGH); pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_DMX_RICHTUNG, OUTPUT); digitalWrite(PIN_DMX_RICHTUNG, HIGH);
  testStart = millis();
  xTaskCreatePinnedToCore(dmxTask, "dmx", 8192, NULL, 5, NULL, 1);
}
