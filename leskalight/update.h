// Updates: Entweder uebertraegt Home Assistant die Firmware im Heimnetz, oder das Geraet laedt sie von GitHub.
// Startet die neue Version nicht richtig, kommt die alte zurueck.
#pragma once
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"
#include "esp_ota_ops.h"
#include "mbedtls/md.h"
#include "mbedtls/sha256.h"
#include <Preferences.h>
#include "dmx.h"
#include "manifest.h"
#include "version.h"

#define REPO "https://github.com/zitroaen/leskalight-dmx-firmware/releases"
const char *const MANIFEST_URL = REPO "/latest/download/lolin32.json";

Manifest neueste = {0, ""};
String updateStatus = "noch nicht nachgesehen";

// Angebot von Home Assistant. Solange es sich meldet, wird GitHub nicht gefragt.
Manifest angebot = {0, ""};
uint32_t haZuletzt = 0, wunschBis = 0, koppelnBis = 0;
bool haDa() { return haZuletzt && millis() - haZuletzt < 5 * 60 * 1000UL; }
bool wunsch() { return wunschBis && (int32_t)(millis() - wunschBis) < 0; }   // Pin 14: Home Assistant soll jetzt uebertragen

bool updateVerfuegbar() { return neueste.build > FW_BUILD || angebot.build > FW_BUILD; }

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

bool githubDa = false;            // GitHub hat geantwortet, auch wenn es dort (bei privatem Repo) nichts gibt
bool sucheUpdate() {
  static char text[512];
  int status = 0;
  Manifest m;
  if (!ladeText(MANIFEST_URL, text, sizeof text, status)) {
    githubDa = status == 404;
    updateStatus = status == 404 ? "noch keine Version veroeffentlicht" : "GitHub nicht erreichbar (" + String(status) + ")";
  } else if (!liesManifest(text, m)) {
    updateStatus = "Antwort von GitHub nicht lesbar";
  } else {
    neueste = m; githubDa = true;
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

  FlashZugriff schutz;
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

// ---------- Uebertragung aus Home Assistant ----------
// Nur wer den Schluessel kennt, darf Firmware uebertragen. Den bekommt der Erste, der fragt.
// Danach gibt es einen neuen nur innerhalb einer Minute, nachdem Pin 14 mit GND verbunden war.
String updateSchluessel() { FlashZugriff schutz; Preferences d; d.begin("update", false); String s = d.getString("schluessel", ""); d.end(); return s; }
String neuerSchluessel() {
  if (updateSchluessel().length() && !(koppelnBis && (int32_t)(millis() - koppelnBis) < 0)) return "";
  char t[65]; for (int i = 0; i < 8; i++) snprintf(t + 8 * i, 9, "%08x", (unsigned)esp_random());
  FlashZugriff schutz;
  Preferences d; d.begin("update", false); d.putString("schluessel", t); d.end();
  koppelnBis = 0;
  return t;
}
String nimmAngebot(const String &text) {                     // {"build":7,"version":"0.4.7"}
  Manifest m;
  if (!liesManifest(text.c_str(), m)) return "Angebot nicht lesbar";
  angebot = m; haZuletzt = millis() | 1;
  neueste = {0, ""};                                         // ab jetzt zaehlt nur, was in Home Assistant liegt
  updateStatus = updateVerfuegbar() ? "Version " + String(m.version) + " liegt in Home Assistant bereit" : "Firmware ist aktuell";
  if (ledMuster != LED_UPDATE_LAEUFT) ledMuster = updateVerfuegbar() ? LED_UPDATE_DA : LED_NORMAL;
  return "";
}

String hexText(const uint8_t *b, int n) { String s; char t[3]; for (int i = 0; i < n; i++) { snprintf(t, 3, "%02x", b[i]); s += t; } return s; }

class Empfang {
 public:
  String fehler;
  bool fertig = false;

  // unterschrift = HMAC-SHA256(Schluessel, "sha256:groesse")
  void beginne(const String &sha, const String &unterschrift, int laenge) {
    fehler = ""; fertig = false; ota = 0; bekommen = 0; groesse = laenge; soll = sha;
    String s = updateSchluessel(), text = sha + ":" + laenge; uint8_t h[32];
    mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), (const uint8_t *)s.c_str(), s.length(), (const uint8_t *)text.c_str(), text.length(), h);
    String ist = hexText(h, 32); uint8_t anders = s.length() != 64 || unterschrift.length() != 64 || sha.length() != 64;
    for (int i = 0; i < 64 && !anders; i++) anders |= ist[i] != unterschrift[i];
    if (anders) { fehler = "Schluessel passt nicht"; return; }
    platz = esp_ota_get_next_update_partition(NULL);
    if (!platz || laenge < 100000 || laenge > (int)platz->size) { fehler = "Falsche Groesse"; return; }
    Serial.printf("Update: Home Assistant uebertraegt %d Bytes\n", laenge);
    eingefroren = true; ledMuster = LED_UPDATE_LAEUFT;
    schutz = new FlashZugriff();                             // Mikrofon aus, bis die Uebertragung vorbei ist
    esp_err_t e = esp_ota_begin(platz, OTA_WITH_SEQUENTIAL_WRITES, &ota);
    if (e != ESP_OK) { fehler = esp_err_to_name(e); ende(); return; }
    mbedtls_sha256_init(&summe); mbedtls_sha256_starts(&summe, 0); offen = true;
  }
  void schreibe(const uint8_t *b, size_t n) {
    if (!offen) return;                                      // Rest einer abgelehnten Datei: lesen und wegwerfen
    esp_err_t e = esp_ota_write(ota, b, n);
    if (e != ESP_OK) { brichAb(esp_err_to_name(e)); return; }
    mbedtls_sha256_update(&summe, b, n); bekommen += n;
  }
  void schliesse() {
    if (!offen) return;
    uint8_t h[32]; mbedtls_sha256_finish(&summe, h);
    if (bekommen != groesse || hexText(h, 32) != soll) { brichAb("Datei unvollstaendig"); return; }
    offen = false; mbedtls_sha256_free(&summe);
    esp_err_t e = esp_ota_end(ota);                          // prueft den Aufbau und die Pruefsumme des Programms
    if (e == ESP_OK) e = esp_ota_set_boot_partition(platz);
    if (e != ESP_OK) { fehler = esp_err_to_name(e); ende(); return; }
    fertig = true;
  }
  void brichAb(const char *grund) {
    if (!offen) return;
    offen = false; mbedtls_sha256_free(&summe); esp_ota_abort(ota); fehler = grund; ende();
  }
 private:
  bool offen = false; esp_ota_handle_t ota = 0; const esp_partition_t *platz = nullptr; mbedtls_sha256_context summe; int groesse = 0, bekommen = 0; String soll;
  FlashZugriff *schutz = nullptr;
  void ende() { delete schutz; schutz = nullptr; eingefroren = false; ledMuster = LED_UPDATE_DA; updateStatus = "Uebertragung fehlgeschlagen: " + fehler; Serial.println("Update: " + updateStatus); }
} empfang;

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
  if (online && pakete > 300 && (haDa() || sucheUpdate() || githubDa)) {   // Licht, WLAN und Update-Weg funktionieren
    { FlashZugriff schutz; esp_ota_mark_app_valid_cancel_rollback(); }
    ungeprueft = false;
    Serial.println("Selbsttest: bestanden, Version wird behalten");
  } else if (millis() > 5 * 60 * 1000UL) {
    Serial.println("Selbsttest: nicht bestanden, zurueck zur alten Version");
    Serial.flush();
    FlashZugriff schutz; esp_ota_mark_app_invalid_rollback_and_reboot();
  }
}
