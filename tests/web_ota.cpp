// Exercise the real WebUI callbacks with simulated AsyncTCP preemption.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
uint32_t now = 100;
void (*interrupt)() = nullptr;
uint32_t millis() {
  const auto sample = now;
  if (auto work = std::exchange(interrupt, nullptr)) work();
  return sample;
}
struct {
  int aborts = 0;
  void (*progress)(size_t, size_t) = nullptr;
  void onProgress(decltype(progress) fn) { progress = fn; }
  void abort() { ++aborts; }
} Update;
struct EspWebUI {
  enum otaStatus { OTA_BEGIN, OTA_PROGRESS, OTA_FINISH, OTA_ERROR };
  enum uploadStatus { UPLOAD_BEGIN, UPLOAD_FINISH, UPLOAD_ERROR };
  void (*event)(otaStatus, const char *) = nullptr;
  int failures = 0, successes = 0;
  std::string error;
  EspWebUI(int, const char *) {}
  void setCallbackOta(decltype(event) fn) { event = fn; }
  void wsUpdateWebText(const char *, const char *msg, bool) { error = msg; }
  void wsUpdateWebDialog(const char *id, const char *) {
    if (!strcmp(id, "ota_update_failed_dialog")) ++failures;
    if (!strcmp(id, "ota_update_done_dialog")) ++successes;
  }
  void wsUpdateOTAprogress(const char *) {}
  void wsShowElementClass(const char *, bool) {}
  void begin() {} void loop() {} void setCredentials(...) {} void setAuthentication(bool) {}
  void setConfigFileSection(...) {} void setCallbackConfigFileReady(...) {}
  void setCallbackUpload(...) {} void setCallbackReload(...) {} void setCallbackWebElementClient(...) {}
};
namespace EspSysUtil {
struct Wdt {
  static Wdt &getInstance() { static Wdt w; return w; }
  bool active = true;
  int enables = 0;
  void enable() { ++enables; active = true; }
  void disable() { assert(active); active = false; }
  bool isActive() { return active; }
};
struct OTA {
  static OTA &getInstance() { static OTA o; return o; }
  bool active = false;
  void setActive(bool on) { active = on; }
  bool isActive() { return active; }
};
struct RestartReason { static void saveLocal(const char *) {} };
}
bool setupMode = false;
struct esp_partition_t { uint32_t address; };
const esp_partition_t running{0x10000}, nextImage{0x1f0000};
const esp_partition_t *boot = &nextImage;
const esp_partition_t *esp_ota_get_running_partition() { return &running; }
const esp_partition_t *esp_ota_get_boot_partition() { return boot; }
struct { struct {bool enable;} auth, sim; } config;
struct { void restart() {} } ESP;
struct muTimer { bool delayOn(bool, int) { return false; } bool cycleTrigger(int) { return false; } };
const char *faviconSvg = "";
const char *deviceUsername() { return ""; }
const char *devicePassword() { return ""; }
using portMUX_TYPE = int;
constexpr int portMUX_INITIALIZER_UNLOCKED = 0;
void portENTER_CRITICAL(int*) {} void portEXIT_CRITICAL(int*) {}
void delay(int) {} void updateAllElements() {} void webUIupdates() {}
void webReadLogBatch(unsigned, const char*) {} void crashDiagnosticsReply(unsigned, const char*) {}
void storeData() {} void startSimData() {}
void dashboardHistoryCyclic() {} void dashboardHistoryReply(unsigned, const char*) {}
void webCallback(const char*, const char*) {}
#define ESP_LOGE(tag, ...) (void)tag
#define ESP_LOGW(tag, ...) (void)tag
#define ESP_LOGD(tag, ...) (void)tag
#include "webUI.cpp"

void block() {
  ++now;
  if (Update.progress) Update.progress(4096, 1966080);
  webUI.event(EspWebUI::OTA_PROGRESS, "1");
}
int main() {
  webUISetup();

  // EspWebUI may report an error for every remaining chunk of one upload.
  webUI.event(EspWebUI::OTA_BEGIN, "");
  webUI.event(EspWebUI::OTA_ERROR, "Flash Write Failed");
  for (int i = 0; i < 150; ++i) webUI.event(EspWebUI::OTA_ERROR, "Aborted");
  assert(wdt.active && wdt.enables == 1 && !ota.isActive());
  assert(webUI.failures == 1 && webUI.error == "Flash Write Failed");
  webUI.failures = wdt.enables = 0;

  webUI.event(EspWebUI::OTA_BEGIN, "");
  // AsyncTCP preempts the loop immediately after it sampled millis().
  interrupt = block;
  webUICyclic();
  assert(ota.isActive() && !wdt.active && !Update.aborts);
  now += 60001;
  interrupt = block; // Newly arrived data invalidates an apparent timeout.
  webUICyclic();
  assert(ota.isActive() && !Update.aborts);
  now += 59000;
  Update.progress(8192, 1966080); // No change in displayed percentage.
  now += 60000;
  webUICyclic();
  assert(ota.isActive() && !Update.aborts);
  ++now;
  webUICyclic();
  for (int i=0; i<150; ++i) webUI.event(EspWebUI::OTA_ERROR, "Aborted");
  assert(!ota.isActive() && wdt.active && wdt.enables == 1 && Update.aborts == 1);
  assert(webUI.failures == 1 && webUI.error.find("timeout") != std::string::npos);

  now = UINT32_MAX-10;
  webUI.event(EspWebUI::OTA_BEGIN, "");
  now = 0;
  Update.progress(4096, 1966080);
  webUICyclic();
  assert(ota.isActive() && Update.aborts == 1);
  webUI.event(EspWebUI::OTA_FINISH, "");
  assert(webUI.successes == 1 && wdt.enables == 2 && !ota.isActive());

  setupMode = true;
  wdt.active = false;
  webUI.event(EspWebUI::OTA_BEGIN, "");
  webUI.event(EspWebUI::OTA_ERROR, "Flash Write Failed");
  webUI.event(EspWebUI::OTA_ERROR, "Aborted");
  assert(webUI.failures == 2 && webUI.error == "Flash Write Failed" && !wdt.active);
  boot = &running;
  webUI.event(EspWebUI::OTA_BEGIN, "");
  webUI.event(EspWebUI::OTA_FINISH, "");
  assert(webUI.failures == 3 && webUI.successes == 1 && !wdt.active);

  assert(wdt.enables == 2);
  ota.setActive(true); // A different OTA transport owns Update.
  Update.progress(4096, 1966080);
  now += 70000;
  webUICyclic();
  assert(ota.isActive() && Update.aborts == 1);
}
