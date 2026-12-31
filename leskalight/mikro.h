// Mikrofon MAX9814 am ADC. Laeuft in einer eigenen Task auf Kern 0 und fuettert die Takterkennung.
#pragma once
#include "esp_adc/adc_continuous.h"
#include "dmx.h"

const int MIKRO_RATE = 20000, MIKRO_BLOCK = 200;   // 10 ms je Block
volatile bool mikroDa = false;                     // die Ruhespannung passt zu einem MAX9814 (1,25 V)
volatile float mikroVolt = 0, mikroLaut = 0;

void mikroTask(void *) {
  adc_continuous_handle_t adc = NULL;
  adc_continuous_handle_cfg_t c = {};
  c.max_store_buf_size = MIKRO_BLOCK * 2 * 8; c.conv_frame_size = MIKRO_BLOCK * 2;
  adc_digi_pattern_config_t p = {};
  p.atten = ADC_ATTEN_DB_12; p.channel = ADC_CHANNEL_4; p.unit = ADC_UNIT_1; p.bit_width = ADC_BITWIDTH_12;
  adc_continuous_config_t k = {};
  k.pattern_num = 1; k.adc_pattern = &p; k.sample_freq_hz = MIKRO_RATE; k.conv_mode = ADC_CONV_SINGLE_UNIT_1; k.format = ADC_DIGI_OUTPUT_FORMAT_TYPE1;
  esp_err_t e = adc_continuous_new_handle(&c, &adc);
  if (e == ESP_OK) e = adc_continuous_config(adc, &k);
  if (e != ESP_OK) { Serial.printf("Mikrofon: %s\n", esp_err_to_name(e)); vTaskDelete(NULL); return; }

  static uint16_t roh[MIKRO_BLOCK];
  static float x[MIKRO_BLOCK];
  float mitte = 0, laut = 0, gut = 0, musik = 0; bool erster = true;
  double uhr = 0, schritt = MIKRO_BLOCK / (double)MIKRO_RATE;
  auto warte = [] { for (;;) { while (mikroPause) vTaskDelay(pdMS_TO_TICKS(5)); mikroMisst = true; if (!mikroPause) return; mikroMisst = false; } };
  warte(); adc_continuous_start(adc);
  uint32_t bloecke = 0;
  for (;;) {
    if (mikroPause) { adc_continuous_stop(adc); mikroMisst = false; warte(); adc_continuous_start(adc); }
    if (++bloecke == 500 && !mikroDa) {                    // nach fuenf Sekunden nichts gefunden: ganz abschalten
      adc_continuous_stop(adc); adc_continuous_deinit(adc); mikroMisst = false;
      Serial.printf("Mikrofon: nicht gefunden, Ruhelage %.2f V, Kontrolle mit analogRead %d\n", mikroVolt, analogRead(PIN_MIKRO));
      vTaskDelete(NULL); return;
    }
    uint32_t n = 0;
    if (adc_continuous_read(adc, (uint8_t *)roh, sizeof roh, &n, 200) != ESP_OK || n < 2) { mikroDa = mikroHoert = false; continue; }
    double t = sek();
    int m = n / 2; float summe = 0;
    // Der ESP32 legt je zwei Messwerte vertauscht ab, deshalb i ^ 1
    for (int i = 0; i < m; i++) { int j = (i ^ 1) < m ? i ^ 1 : i; x[i] = roh[j] & 0x0fff; summe += x[i]; }
    summe /= m;
    if (erster) { mitte = summe; erster = false; }
    mitte += (summe - mitte) * 0.02f;
    float q = 0;
    for (int i = 0; i < m; i++) { x[i] = (x[i] - mitte) / 1500; q += x[i] * x[i]; }   // 1500 Stufen: voller Ausschlag des MAX9814
    laut += (sqrtf(q / m) - laut) * 0.05f;
    mikroLaut = laut; mikroVolt = 0.13f + mitte * 0.00078f;                            // grobe Umrechnung reicht hier
    gut += ((mikroVolt > 0.8f && mikroVolt < 1.8f ? 1 : 0) - gut) * 0.01f;
    mikroDa = gut > 0.6f;
    // Die Bloecke kommen etwas unregelmaessig an, die Uhr glaettet das
    uhr += schritt;
    double abw = t - uhr;
    if (fabs(abw) > 0.1) uhr = t; else { uhr += abw * 0.05; schritt += abw * 0.001; }
    if (!mikroDa || quelle == Q_TEMPO) { mikroHoert = false; musik = 0; continue; }
    mitOhr([&](Takt &o) { o.block(x, m, uhr); });
    // Musik gilt als erkannt, wenn das Tempo eine Weile eindeutig ist. Bei kurzer Unsicherheit bleibt es dabei.
    float ziel = mikroDa && takt.sicher > 0.45f && takt.teil != T_STILLE ? 1 : 0;
    musik += (ziel - musik) * (ziel > musik ? 0.004f : 0.0008f);
    mikroHoert = mikroDa && musik > (mikroHoert ? 0.25f : 0.5f);
  }
}

// Erst starten, wenn das WLAN steht und eine neue Version bestaetigt ist, denn beides schreibt ins Flash
void starteMikro() {
#ifndef OHNE_MIKRO
  pinMode(PIN_MIKRO_GAIN, INPUT);
  xTaskCreatePinnedToCore(mikroTask, "mikro", 6144, NULL, 3, NULL, 0);
#endif
}
