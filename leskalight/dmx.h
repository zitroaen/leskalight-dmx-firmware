// DMX-Ausgabe und Testablauf. Laeuft in einer eigenen Task, damit WLAN und Webseite das Licht nicht stoeren.
#pragma once
#include "driver/uart.h"
#include "pins.h"

const int ADRESSE = 113;          // Moving Head im 11-Kanal-Modus: A113, CH11
const uart_port_t DMX = UART_NUM_2;
const int BREAK_US = 176;         // Pause vor jedem Paket, DMX verlangt beim Senden mindestens 92 us
const int MAB_US = 16;            // danach kurz HIGH, mindestens 12 us

enum { PAN = 1, PAN_FEIN, TILT, TILT_FEIN, TEMPO, DIMMER, STROBE, ROT, GRUEN, BLAU, WEISS, KANAELE = WEISS };
const char *const NAMEN[KANAELE + 1] = {"", "pan", "panfein", "tilt", "tiltfein", "tempo", "dimmer", "strobe", "rot", "gruen", "blau", "weiss"};

enum Modus { TEST, HAND };
enum LedMuster { LED_NORMAL, LED_UPDATE_DA, LED_UPDATE_LAEUFT };
volatile Modus modus = TEST;
volatile LedMuster ledMuster = LED_NORMAL;
volatile bool eingefroren = false;   // waehrend eines Updates bleibt das letzte Bild stehen
volatile uint32_t pakete = 0, testStart = 0;
uint8_t dmx[513];                 // dmx[0] ist der Startcode 0, dmx[1] bis dmx[512] sind die Kanaele

void setze(int kanal, int wert) { dmx[ADRESSE + kanal - 1] = constrain(wert, 0, 255); }
int hole(int kanal) { return dmx[ADRESSE + kanal - 1]; }

void lage(int kanal, float x) {   // 0.0 bis 1.0, Grob- und Feinkanal zusammen
  uint16_t w = constrain(x, 0.0f, 1.0f) * 65535;
  setze(kanal, w >> 8); setze(kanal + 1, w & 255);
}
void farbe(int r, int g, int b, int w) { setze(ROT, r); setze(GRUEN, g); setze(BLAU, b); setze(WEISS, w); }
void grundstellung() {
  lage(PAN, 0.5); lage(TILT, 0.5);
  setze(TEMPO, 0); setze(DIMMER, 0); setze(STROBE, 0); farbe(0, 0, 0, 0);
}

// Ein Durchlauf: Farben, Helligkeit, Drehen, Neigen, Kreis
const uint16_t DAUER[] = {3000, 2000, 2000, 2000, 2000, 5000, 10000, 10000, 15000};
const int SCHRITTE = sizeof DAUER / sizeof DAUER[0];

void testBild(uint32_t t) {
  uint32_t gesamt = 0;
  for (int i = 0; i < SCHRITTE; i++) gesamt += DAUER[i];
  t %= gesamt;
  int s = 0;
  while (t >= DAUER[s]) t -= DAUER[s++];

  // Erst alles ausrechnen, dann einmal setzen
  float x = (float)t / DAUER[s], welle = sinf(2 * PI * x), pan = 0.5, tilt = 0.5;
  int r = 0, g = 0, b = 0, w = 0, hell = s > 0 ? 180 : 0;
  switch (s) {
    case 1: r = 255; break;
    case 2: g = 255; break;
    case 3: b = 255; break;
    case 4: w = 255; break;
    case 5: w = 255; hell = 255 * sinf(PI * x); break;
    case 6: b = 255; pan += 0.17 * welle; break;
    case 7: g = 255; tilt += 0.17 * welle; break;
    case 8: {
      float weite = 0.12 * sinf(PI * x);   // beginnt und endet in der Mitte
      pan += weite * sinf(6 * PI * x); tilt += weite * cosf(6 * PI * x);
      r = 127 + 127 * sinf(4 * PI * x); g = 127 + 127 * sinf(4 * PI * x + 2.1f); b = 127 + 127 * sinf(4 * PI * x + 4.2f);
      break;
    }
  }
  lage(PAN, pan); lage(TILT, tilt); setze(TEMPO, 0); setze(STROBE, 0); setze(DIMMER, hell); farbe(r, g, b, w);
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
    if (modus == TEST && !eingefroren) testBild(millis() - testStart);
    zeigeLed(millis());
    if (uart_wait_tx_done(DMX, pdMS_TO_TICKS(100)) == ESP_OK) {
      ruhepegel(false); delayMicroseconds(BREAK_US);
      ruhepegel(true);  delayMicroseconds(MAB_US);
      uart_write_bytes(DMX, dmx, sizeof dmx);
      pakete = pakete + 1;
    }
    if (xTaskDelayUntil(&takt, pdMS_TO_TICKS(30)) == pdFALSE) { takt = xTaskGetTickCount(); vTaskDelay(1); }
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
  grundstellung();
  testStart = millis();
  xTaskCreatePinnedToCore(dmxTask, "dmx", 4096, NULL, 5, NULL, 1);
}
