#include <LittleFS.h>
#include <crashDiagnostics.h>
#include <dashboardHistory.h>
#include <Update.h>
#include <atomic>
#include <esp_ota_ops.h>
#include <basics.h>
#include <favicon.h>
#include <km271.h>
#include <language.h>
#include <message.h>
#include <oilmeter.h>
#include <sensor.h>
#include <simulation.h>
#include <webUI.h>
#include <webUIhelper.h>
#include <webUIupdates.h>

const int MAX_WS_CLIENT = 3;
const int CHUNK_SIZE = 1024;

/* P R O T O T Y P E S ********************************************************/
void webCallback(const char *elementId, const char *value);

/* D E C L A R A T I O N S ****************************************************/
static muTimer heartbeatTimer = muTimer();  // timer to refresh other values
static muTimer simulationTimer = muTimer(); // timer to refresh other values
static muTimer logReadTimer = muTimer();    // timer to refresh other values
static muTimer otaUpdateTimer = muTimer();  // timer to refresh other values
static muTimer onLoadTimer = muTimer();     // timer to refresh other values

EspWebUI webUI(80, faviconSvg);

static const char *TAG = "WEB"; // LOG TAG
static bool webInitDone = false;
static bool simulationInit = false;
static const size_t BUFFER_SIZE = 512;
static bool onLoadRequest = false;

// Web UI commands arrive on the AsyncTCP task and are executed on the loop
// task. This used to be a single element/value pair plus a flag, which lost
// any message that arrived before the previous one was consumed, and could
// hand webCallback() the element ID of one message with the value of the
// next - i.e. apply one control's value to a different config field or boiler
// command. Use a small ring buffer guarded by a critical section, the same
// shape already used for the MQTT command queue.
struct s_webCallbackMsg {
  uint32_t clientId;
  char elementID[32];
  char value[256];
};
#define WEB_CALLBACK_QUEUE_LEN 8
static s_webCallbackMsg webCallbackQueue[WEB_CALLBACK_QUEUE_LEN];
static volatile uint8_t webCallbackHead = 0;
static volatile uint8_t webCallbackTail = 0;
static portMUX_TYPE webCallbackMux = portMUX_INITIALIZER_UNLOCKED;

static auto &wdt = EspSysUtil::Wdt::getInstance();
static auto &ota = EspSysUtil::OTA::getInstance();

// AsyncTCP reports progress while the loop checks for abandoned browser uploads.
// One atomic value lets only the current upload claim completion or timeout.
static constexpr uint32_t OTA_STALL_TIMEOUT = 60000;
static std::atomic<uint32_t> webOtaLastActivity{0};
static bool webOtaRestoreWdt = false;

static uint32_t webOtaTimestamp() {
  const uint32_t now = millis();
  return now ? now : UINT32_MAX; // Zero means idle, including at millis() rollover.
}

static void webOtaProgress(size_t, size_t) {
  // Update reports each flash block, even if the displayed percentage is unchanged.
  // Do not start a timeout for ArduinoOTA or GitHub updates.
  uint32_t last = webOtaLastActivity.load();
  if (last) webOtaLastActivity.compare_exchange_strong(last, webOtaTimestamp());
}

static bool firmwareUpdateSelected() {
  const auto *running = esp_ota_get_running_partition(), *boot = esp_ota_get_boot_partition();
  return running && boot && running->address != boot->address;
}

static void finishWebOta(const char *error) {
  ota.setActive(false);
  if (webOtaRestoreWdt) wdt.enable();
  if (error) {
    ESP_LOGE(TAG, "Web OTA failed: %s", error);
    webUI.wsUpdateWebText("p00_ota_upd_err", error, false);
    webUI.wsUpdateWebDialog("ota_update_failed_dialog", "open");
  } else {
    webUI.wsUpdateOTAprogress("100");
    webUI.wsUpdateWebDialog("ota_update_done_dialog", "open");
  }
}

static void handleWebOta(EspWebUI::otaStatus state, const char *msg) {
  switch (state) {
  case EspWebUI::OTA_BEGIN:
    ota.setActive(true);
    webOtaRestoreWdt = wdt.isActive();
    if (webOtaRestoreWdt) wdt.disable();
    webOtaLastActivity = webOtaTimestamp();
    break;
  case EspWebUI::OTA_PROGRESS:
    if (webOtaLastActivity.load()) webUI.wsUpdateOTAprogress(msg);
    break;
  case EspWebUI::OTA_FINISH:
    if (webOtaLastActivity.exchange(0))
      finishWebOta(firmwareUpdateSelected() ? nullptr : "OTA boot partition unchanged");
    break;
  case EspWebUI::OTA_ERROR:
    // EspWebUI can report the same error for every remaining upload chunk.
    if (webOtaLastActivity.exchange(0)) finishWebOta(msg);
    break;
  }
}

static void checkWebOtaTimeout() {
  // Read activity BEFORE the clock. A callback between the two reads can
  // otherwise make unsigned elapsed time wrap. Recheck before aborting.
  uint32_t last = webOtaLastActivity.load();
  if (last && uint32_t(millis() - last) > OTA_STALL_TIMEOUT &&
      webOtaLastActivity.compare_exchange_strong(last, 0)) {
    Update.abort();
    finishWebOta("upload aborted (timeout)");
  }
}

// WebSocket commands are executed on the loop task.
static bool queueWebCommand(uint32_t clientId, const char *elementID, const char *elementValue) {
  if (!elementID || !elementValue || strlen(elementID) >= sizeof(webCallbackQueue[0].elementID) ||
      strlen(elementValue) >= sizeof(webCallbackQueue[0].value)) return false;
  portENTER_CRITICAL(&webCallbackMux);
  uint8_t next = (webCallbackHead + 1) % WEB_CALLBACK_QUEUE_LEN;
  bool available = next != webCallbackTail;
  if (available) {
    webCallbackQueue[webCallbackHead].clientId = clientId;
    snprintf(webCallbackQueue[webCallbackHead].elementID, sizeof(webCallbackQueue[0].elementID), "%s", elementID);
    snprintf(webCallbackQueue[webCallbackHead].value, sizeof(webCallbackQueue[0].value), "%s", elementValue);
    webCallbackHead = next;
  }
  portEXIT_CRITICAL(&webCallbackMux);
  return available;
}

void applyWebAccessSettings() {
  webUI.setCredentials(deviceUsername(), devicePassword());
  webUI.setAuthentication(setupMode || config.auth.enable);
}

/**
 * *******************************************************************
 * @brief   cyclic call for webUI - creates all webUI elements
 * @param   none
 * @return  none
 * *******************************************************************/
void webUISetup() {
  webUI.setConfigFileSection("km271");
  webUI.setCallbackConfigFileReady([]() { return !ota.isActive(); });

  Update.onProgress(webOtaProgress);
  webUI.setCallbackOta(handleWebOta);

  webUI.setCallbackUpload([](EspWebUI::uploadStatus uploadState, const char *msg) {
    switch (uploadState) {
    case EspWebUI::UPLOAD_BEGIN:
      webUI.wsUpdateWebText("upload_status_txt", msg, false);
      break;
    case EspWebUI::UPLOAD_FINISH:
      // Executed on the loop task after the checked file was committed.
      // Reboot before configCyclic can save the old in-memory configuration.
      EspSysUtil::RestartReason::saveLocal("configuration restored/imported");
      storeData();
      delay(300);
      ESP.restart();
      break;
    case EspWebUI::UPLOAD_ERROR:
      webUI.wsUpdateWebText("upload_status_txt", msg, false);
      break;
    }
  });

  // callback for reload
  webUI.setCallbackReload([]() { onLoadRequest = true; });

  // callback for web elements - queue elementID and value, executed by webCallback() in the cyclic loop
  webUI.setCallbackWebElementClient([](uint32_t clientId, const char *elementID, const char *elementValue) {
    if (!queueWebCommand(clientId, elementID, elementValue)) ESP_LOGW(TAG, "Web command queue full or invalid input");
  });

  applyWebAccessSettings();

  webUI.begin();

} // END SETUP

/**
 * *******************************************************************
 * @brief   cyclic call for webUI - refresh elements by change
 * @param   none
 * @return  none
 * *******************************************************************/
void webUICyclic() {

  dashboardHistoryCyclic();
  webUI.loop();

  // request for update alle elements - not faster than every 1s
  if (onLoadRequest && onLoadTimer.cycleTrigger(1000)) {
    updateAllElements();
    onLoadRequest = false;
    ESP_LOGD(TAG, "updateAllElements()");
  }

  // handling of update webUI elements
  webUIupdates();

  // handling of callback information - drain everything queued since last time
  while (true) {
    s_webCallbackMsg msg;
    portENTER_CRITICAL(&webCallbackMux);
    bool haveMsg = (webCallbackTail != webCallbackHead);
    if (haveMsg) {
      msg = webCallbackQueue[webCallbackTail];
      webCallbackTail = (webCallbackTail + 1) % WEB_CALLBACK_QUEUE_LEN;
    }
    portEXIT_CRITICAL(&webCallbackMux);
    if (!haveMsg) {
      break;
    }
    if (strcmp(msg.elementID, "dashboard_history") == 0) dashboardHistoryReply(msg.clientId, msg.value);
    else if (strcmp(msg.elementID, "logger_read") == 0) webReadLogBatch(msg.clientId, msg.value);
    else if (strcmp(msg.elementID, "crash_diagnostics") == 0) crashDiagnosticsReply(msg.clientId, msg.value);
    else webCallback(msg.elementID, msg.value);
  }

  checkWebOtaTimeout();

  // in simulation mode, load simdata and display simModeBar
  if (simulationTimer.delayOn(config.sim.enable && !simulationInit && !setupMode, 5000)) {
    simulationInit = true;
    webUI.wsShowElementClass("simModeBar", true);
    startSimData();
  }

  webInitDone = true; // init done
}
