// Updates von GitHub: nachsehen, laden, installieren. Startet die neue Version nicht richtig, kommt die alte zurueck.
#pragma once
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"
#include "esp_ota_ops.h"
#include "dmx.h"
#include "manifest.h"
#include "version.h"

#define REPO "https://github.com/zitroaen/leskalight-dmx-firmware/releases"
const char *const MANIFEST_URL = REPO "/latest/download/lolin32.json";

Manifest neueste = {0, ""};
String updateStatus = "noch nicht nachgesehen";

bool updateVerfuegbar() { return neueste.build > FW_BUILD; }

esp_http_client_config_t httpEinstellungen(const char *url) {
  esp_http_client_config_t c = {};
  c.url = url;
  c.crt_bundle_attach = esp_crt_bundle_attach;   // Verbindung nur mit gueltigem Zertifikat
  c.timeout_ms = 15000;
  c.buffer_size = 4096;                          // GitHub leitet auf sehr lange Adressen um
  c.buffer_size_tx = 4096;
  return c;
}

bool ladeText(const char *url, char *ziel, int groesse, int &status) {
  esp_http_client_config_t c = httpEinstellungen(url);
  esp_http_client_handle_t h = esp_http_client_init(&c);
  if (!h) return false;
  bool gut = false;
  status = 0;
  for (int versuch = 0; versuch < 5; versuch++) {
    if (esp_http_client_open(h, 0) != ESP_OK) break;
    if (esp_http_client_fetch_headers(h) < 0) break;
    status = esp_http_client_get_status_code(h);
    if (status == 301 || status == 302 || status == 303 || status == 307 || status == 308) {
      if (esp_http_client_set_redirection(h) != ESP_OK) break;
      esp_http_client_close(h);
      continue;
    }
    if (status == 200) {
      int n = esp_http_client_read_response(h, ziel, groesse - 1);
      if (n >= 0) { ziel[n] = 0; gut = true; }
    }
    break;
  }
  esp_http_client_close(h);
  esp_http_client_cleanup(h);
  return gut;
}

bool sucheUpdate() {
  static char text[512];
  int status = 0;
  Manifest m;
  if (!ladeText(MANIFEST_URL, text, sizeof text, status)) {
    updateStatus = status == 404 ? "noch keine Version veroeffentlicht" : "GitHub nicht erreichbar (" + String(status) + ")";
  } else if (!liesManifest(text, m)) {
    updateStatus = "Antwort von GitHub nicht lesbar";
  } else {
    neueste = m;
    updateStatus = updateVerfuegbar() ? "Version " + String(m.version) + " ist verfuegbar" : "Firmware ist aktuell";
    if (ledMuster != LED_UPDATE_LAEUFT) ledMuster = updateVerfuegbar() ? LED_UPDATE_DA : LED_NORMAL;
    Serial.println("Update: " + updateStatus);
    return true;
  }
  Serial.println("Update: " + updateStatus);
  return false;
}

void installiere() {
  char url[160];
  snprintf(url, sizeof url, REPO "/download/v%s/leskalight-lolin32.bin", neueste.version);
  Serial.printf("Update: lade Version %s\n", neueste.version);
  eingefroren = true; ledMuster = LED_UPDATE_LAEUFT;

  esp_http_client_config_t http = httpEinstellungen(url);
  esp_https_ota_config_t ota = {};
  ota.http_config = &http;
  esp_https_ota_handle_t h = NULL;
  esp_err_t e = esp_https_ota_begin(&ota, &h);
  if (e == ESP_OK) {
    int gesamt = esp_https_ota_get_image_size(h), gemeldet = 0;
    while ((e = esp_https_ota_perform(h)) == ESP_ERR_HTTPS_OTA_IN_PROGRESS) {
      int p = gesamt > 0 ? esp_https_ota_get_image_len_read(h) * 100LL / gesamt : 0;
      if (p >= gemeldet + 10) { gemeldet = p / 10 * 10; Serial.printf("Update: %d %%\n", gemeldet); }
    }
    if (e == ESP_OK && !esp_https_ota_is_complete_data_received(h)) e = ESP_ERR_INVALID_SIZE;
    if (e == ESP_OK) e = esp_https_ota_finish(h);   // prueft auch die Pruefsumme der Datei
    else esp_https_ota_abort(h);
  }
  if (e == ESP_OK) {
    Serial.println("Update: fertig, Neustart");
    Serial.flush();
    delay(300);
    ESP.restart();
  }
  updateStatus = String("Installation fehlgeschlagen: ") + esp_err_to_name(e);
  Serial.println("Update: " + updateStatus);
  eingefroren = false; ledMuster = LED_UPDATE_DA;
}

// ---------- Selbsttest nach einem Update ----------
extern "C" bool verifyRollbackLater() { return true; }   // wir bestaetigen die neue Version selbst

bool ungeprueft = false;
void starteSelbsttest() {
  esp_ota_img_states_t z;
  ungeprueft = esp_ota_get_state_partition(esp_ota_get_running_partition(), &z) == ESP_OK && z == ESP_OTA_IMG_PENDING_VERIFY;
  if (ungeprueft) Serial.println("Selbsttest: neue Version laeuft auf Probe");
}
void pruefeSelbsttest(bool online) {
  if (!ungeprueft) return;
  if (online && pakete > 300 && sucheUpdate()) {         // Licht, WLAN und Update-Weg funktionieren
    esp_ota_mark_app_valid_cancel_rollback(); ungeprueft = false;
    Serial.println("Selbsttest: bestanden, Version wird behalten");
  } else if (millis() > 5 * 60 * 1000UL) {
    Serial.println("Selbsttest: nicht bestanden, zurueck zur alten Version");
    Serial.flush();
    esp_ota_mark_app_invalid_rollback_and_reboot();
  }
}
