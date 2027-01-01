#include <basics.h>
#include <alarmInput.h>
#include <WiFiMgn.h>
#include <github.h>
#include <language.h>
#include <message.h>
#include <webUI.h>
#include <webUIupdates.h>

/* S E T T I N G S ****************************************************/
#define WEBUI_SLOW_REFRESH_TIME_MS 500
#define WEBUI_FAST_REFRESH_TIME_MS 100

/* P R O T O T Y P E S ********************************************************/
void updateOilmeterElements(bool forceUpdate);
void updateSensorElements(bool forceUpdate);
void updateSystemInfoElements();

/* D E C L A R A T I O N S ****************************************************/
static muTimer refreshTimerSingle = muTimer(); // timer to refresh other values
static muTimer refreshTimerAll = muTimer();    // timer to refresh other values
static muTimer otaProgessTimer = muTimer();    // timer to refresh other values

static s_km271_status kmStatusCpy;
static s_km271_status *pkmStatus = km271GetStatusValueAdr();
static s_km271_config_str *pkmConfigStr = km271GetConfigStringsAdr();
static s_km271_config_num *pkmConfigNum = km271GetConfigValueAdr();

static char tmpMessage[300] = {'\0'};
static bool alarmForceUpdate = true;
static AlarmState previousInput = AlarmState::Disabled;
static bool timerForceUpdate = true;
static bool refreshRequest = false;
static uint16_t chartSnapshotValid = 0;
static bool km271RefreshActiveOld = false;
static int UpdateCntSlow = 0;
static int UpdateCntRefresh = 0;
static unsigned long hashKmCfgNumOld, hashKmCfgStrOld;
static JsonDocument jsonDoc;
static JsonDocument kmCfgJsonDoc;
static const char *TAG = "WEB"; // LOG TAG
static auto &ota = EspSysUtil::OTA::getInstance();
static auto &wdt = EspSysUtil::Wdt::getInstance();
GithubRelease ghLatestRelease;
GithubReleaseInfo ghReleaseInfo;

// convert minutes to human readable structure
timeComponents convertMinutes(int totalMinutes) {
  int minutesPerYear = 525600; // 365 days * 24 hours * 60 minutes
  int minutesPerDay = 1440;    // 24 hours * 60 minutes
  int minutesPerHour = 60;

  timeComponents result;

  result.years = totalMinutes / minutesPerYear;
  int remainingMinutes = totalMinutes % minutesPerYear;

  result.days = remainingMinutes / minutesPerDay;
  remainingMinutes %= minutesPerDay;

  result.hours = remainingMinutes / minutesPerHour;
  remainingMinutes %= minutesPerHour;

  result.minutes = remainingMinutes;

  return result;
}

/**
 * *******************************************************************
 * @brief   update all values (only call once)
 * @param   none
 * @return  none
 * *******************************************************************/
void updateAllElements() {

  refreshRequest = true;         // start combined json refresh
  km271RefreshActiveOld = false; // reset reminder for refreshBar

  // Resend the complete alarm snapshot to a newly connected browser.
  alarmForceUpdate = true;
  timerForceUpdate = true;

  updateOilmeterElements(true);
  updateSensorElements(true);
  webUI.wsUpdateWebLanguage(LANG::CODE[config.lang]);
  webUI.wsUpdateWebText("history_series_mask", static_cast<long>(config.history_series), false);
  webUI.wsShowElementClass("simModeBar", config.sim.enable);
  webUpdateLog(true);

  if (setupMode) {
    webUI.wsShowElementClass("setupModeBar", true);
  }
}

/**
 * *******************************************************************
 * @brief   update Sensor informations
 * @param   none
 * @return  none
 * *******************************************************************/
void updateSensorElements(bool forceUpdate) {

  if (config.sensor.ch1_enable) {

    static char ch1_name[32];
    if (strcmp(config.sensor.ch1_name, ch1_name) != 0 || forceUpdate) {
      webUI.wsUpdateWebText("p01_sens1_name", config.sensor.ch1_name, false);
      strncpy(ch1_name, config.sensor.ch1_name, sizeof(ch1_name));
    }
    static char ch1_desc[32];
    if (strcmp(config.sensor.ch1_description, ch1_desc) != 0 || forceUpdate) {
      webUI.wsUpdateWebText("p01_sens1_description", config.sensor.ch1_description, false);
      strncpy(ch1_desc, config.sensor.ch1_description, sizeof(ch1_desc));
    }
    static float ch1_value;
    if (ch1_value != sensor.ch1_temp || forceUpdate) {
      ch1_value = sensor.ch1_temp;
      if (sensor.ch1_temp == -127) {
        webUI.wsUpdateWebText("p01_sens1_value", "--", false);
      } else {
        webUI.wsUpdateWebText("p01_sens1_value", sensor.ch1_temp, false);
      }
    }
  }
  if (config.sensor.ch2_enable) {
    static char ch2_name[32];
    if (strcmp(config.sensor.ch2_name, ch2_name) != 0 || forceUpdate) {
      webUI.wsUpdateWebText("p01_sens2_name", config.sensor.ch2_name, false);
      strncpy(ch2_name, config.sensor.ch2_name, sizeof(ch2_name));
    }
    static char ch2_desc[32];
    if (strcmp(config.sensor.ch2_description, ch2_desc) != 0 || forceUpdate) {
      webUI.wsUpdateWebText("p01_sens2_description", config.sensor.ch2_description, false);
      strncpy(ch2_desc, config.sensor.ch2_description, sizeof(ch2_desc));
    }
    static float ch2_value;
    if (ch2_value != sensor.ch2_temp || forceUpdate) {
      if (sensor.ch2_temp == -127) {
        webUI.wsUpdateWebText("p01_sens2_value", "--", false);
      } else {
        webUI.wsUpdateWebText("p01_sens2_value", sensor.ch2_temp, false);
      }
      ch2_value = sensor.ch2_temp;
    }
  }
}

/**
 * *******************************************************************
 * @brief   update System informations
 * @param   none
 * @return  none
 * *******************************************************************/
void updateOilmeterElements(bool forceUpdate) {

  static long oilcounter, oilcounterOld;
  static double oilcounterVirtOld = 0.0;

  if (config.oilmeter.use_hardware_meter) {
    oilcounter = getOilmeter();
    if (forceUpdate || oilcounter != oilcounterOld) {
      oilcounterOld = oilcounter;

      // Oilmeter value in controlTab
      snprintf(tmpMessage, sizeof(tmpMessage), "%0.2f", float(oilcounter) / 100);
      webUI.wsUpdateWebText("p02_oilmeter_act", tmpMessage, false);
      snprintf(tmpMessage, sizeof(tmpMessage), "%lu", (oilcounter));
      webUI.wsUpdateWebText("p02_oilmeter_set", tmpMessage, true);

      // Oilmeter value in dashboardTab
      snprintf(tmpMessage, sizeof(tmpMessage), "%0.2f  L", float(oilcounter) / 100);
      webUI.wsUpdateWebText("p01_hw_oilmeter", tmpMessage, false);
    }
  }
  if (config.oilmeter.use_virtual_meter) {
    if (forceUpdate || pkmStatus->BurnerCalcOilConsumption != oilcounterVirtOld) {
      oilcounterVirtOld = pkmStatus->BurnerCalcOilConsumption;

      // Oilmeter value in dashboardTab
      snprintf(tmpMessage, sizeof(tmpMessage), "%0.2f  L", float(pkmStatus->BurnerCalcOilConsumption));
      webUI.wsUpdateWebText("p01_v_oilmeter", tmpMessage, false);
    }
  }
}

/**
 * *******************************************************************
 * @brief   update System informations
 * @param   none
 * @return  none
 * *******************************************************************/
void updateGpioSettings() {

  webUI.initJsonBuffer(jsonDoc);

  webUI.addJson(jsonDoc, "cfg_gpio_km271_RX", config.gpio.km271_RX);
  webUI.addJson(jsonDoc, "cfg_gpio_km271_TX", config.gpio.km271_TX);
  webUI.addJson(jsonDoc, "cfg_gpio_led_heartbeat", config.gpio.led_heartbeat);
  webUI.addJson(jsonDoc, "cfg_gpio_led_logmode", config.gpio.led_logmode);
  webUI.addJson(jsonDoc, "cfg_gpio_led_wifi", config.gpio.led_wifi);
  webUI.addJson(jsonDoc, "cfg_gpio_led_oilcounter", config.gpio.led_oilcounter);
  webUI.addJson(jsonDoc, "cfg_gpio_trigger_oilcounter", config.gpio.trigger_oilcounter);
  webUI.addJson(jsonDoc, "cfg_eth_gpio_sck", config.eth.gpio_sck);
  webUI.addJson(jsonDoc, "cfg_eth_gpio_mosi", config.eth.gpio_mosi);
  webUI.addJson(jsonDoc, "cfg_eth_gpio_miso", config.eth.gpio_miso);
  webUI.addJson(jsonDoc, "cfg_eth_gpio_cs", config.eth.gpio_cs);
  webUI.addJson(jsonDoc, "cfg_eth_gpio_irq", config.eth.gpio_irq);
  webUI.addJson(jsonDoc, "cfg_eth_gpio_rst", config.eth.gpio_rst);
  webUI.addJson(jsonDoc, "cfg_eth_gpio_lvl_shift", config.eth.gpio_lvl_shift);

  webUI.wsUpdateWebJSON(jsonDoc);
  webUI.wsUpdateWebState("cfg_eth_lvl_shift_en", config.eth.lvl_shift_en);
}

/**
 * *******************************************************************
 * @brief   update System informations
 * @param   none
 * @return  none
 * *******************************************************************/
void updateSystemInfoElements() {
  if (EspSysUtil::OTA::getInstance().isActive()) return;

  webUI.initJsonBuffer(jsonDoc);

  // Network information
  updateWiFiSignal();
  const bool wifiConnected = wifiIsConnected();
  webUI.addJson(jsonDoc, "p09_wifi_ip", wifi.ipAddress);
  webUI.addJson(jsonDoc, "p09_wifi_status", wifiConnected ? WEB_TXT::CONNECTED[config.lang] : WEB_TXT::NOT_CONNECTED[config.lang]);
  if (wifiConnected) {
    snprintf(tmpMessage, sizeof(tmpMessage), "%i %%", wifi.signal);
    webUI.addJson(jsonDoc, "p09_wifi_signal", tmpMessage);
    snprintf(tmpMessage, sizeof(tmpMessage), "%ld dbm", wifi.rssi);
    webUI.addJson(jsonDoc, "p09_wifi_rssi", tmpMessage);
  } else {
    webUI.addJson(jsonDoc, "p09_wifi_signal", "—");
    webUI.addJson(jsonDoc, "p09_wifi_rssi", "—");
  }

  if (!wifiConnected) {
    webUI.addJson(jsonDoc, "p00_wifi_icon", "i_wifi_nok");
  } else if (wifi.rssi < -80) {
    webUI.addJson(jsonDoc, "p00_wifi_icon", "i_wifi_1");
  } else if (wifi.rssi < -70) {
    webUI.addJson(jsonDoc, "p00_wifi_icon", "i_wifi_2");
  } else if (wifi.rssi < -60) {
    webUI.addJson(jsonDoc, "p00_wifi_icon", "i_wifi_3");
  } else {
    webUI.addJson(jsonDoc, "p00_wifi_icon", "i_wifi_4");
  }

  webUI.addJson(jsonDoc, "p09_eth_ip", strlen(eth.ipAddress) ? eth.ipAddress : "-.-.-.-");
  webUI.addJson(jsonDoc, "p09_eth_status", eth.connected ? WEB_TXT::CONNECTED[config.lang] : WEB_TXT::NOT_CONNECTED[config.lang]);

  if (config.eth.enable) {
    if (eth.connected) {
      webUI.addJson(jsonDoc, "p00_eth_icon", "i_eth_ok");
      snprintf(tmpMessage, sizeof(tmpMessage), "%d Mbps", eth.linkSpeed);
      webUI.addJson(jsonDoc, "p09_eth_link_speed", tmpMessage);
      webUI.addJson(jsonDoc, "p09_eth_full_duplex", eth.fullDuplex ? WEB_TXT::FULL_DUPLEX[config.lang] : "---");

    } else {
      webUI.addJson(jsonDoc, "p00_eth_icon", "i_eth_nok");
      webUI.addJson(jsonDoc, "p09_eth_link_speed", "---");
      webUI.addJson(jsonDoc, "p09_eth_full_duplex", "---");
    }
  } else {
    webUI.addJson(jsonDoc, "p00_eth_icon", "");
    webUI.addJson(jsonDoc, "p09_eth_link_speed", "---");
    webUI.addJson(jsonDoc, "p09_eth_full_duplex", "---");
  }

  // MQTT Status
  webUI.addJson(jsonDoc, "p09_mqtt_status", config.mqtt.enable ? WEB_TXT::ACTIVE[config.lang] : WEB_TXT::INACTIVE[config.lang]);
  const char *mqttConnection = mqttIsConnecting() ? WEB_TXT::CONNECTING[config.lang]
                              : mqttIsConnected() ? WEB_TXT::CONNECTED[config.lang] : WEB_TXT::NOT_CONNECTED[config.lang];
  webUI.addJson(jsonDoc, "p09_mqtt_connection", mqttConnection);
  webUI.addJson(jsonDoc, "p12_mqtt_connection", mqttConnection);
  const char *mqttConnectionState = !config.mqtt.enable || setupMode ? "inactive"
                                    : mqttIsConnecting() ? "connecting"
                                    : mqttIsConnected() ? "connected" : "disconnected";
  webUI.addJson(jsonDoc, "p12_mqtt_connection_state", mqttConnectionState);
  webUI.wsUpdateWebDisabled("p12_mqtt_test_btn", !config.mqtt.enable || setupMode || mqttIsReconnecting());

  if (mqttGetLastError() != nullptr) {
    webUI.addJson(jsonDoc, "p09_mqtt_last_err", mqttGetLastError());
  } else {
    webUI.addJson(jsonDoc, "p09_mqtt_last_err", "---");
  }

  // ESP informations
  const auto &firmware = getFirmwareInfo();
  const uint32_t firmwareSize = firmware.size;
  const uint32_t firmwareCapacity = firmware.capacity;
  const uint32_t heapSize = ESP.getHeapSize();
  const uint32_t freeHeap = ESP.getFreeHeap();
  if (firmwareCapacity) {
    webUI.addJson(jsonDoc, "p09_esp_flash_usage", firmware.usagePercent);
  } else {
    webUI.addJson(jsonDoc, "p09_esp_flash_usage", "--");
  }
  webUI.addJson(jsonDoc, "p09_firmware_size", firmwareSize / 1000.0f);
  webUI.addJson(jsonDoc, "p09_firmware_capacity", firmwareCapacity / 1000.0f);
  webUI.addJson(jsonDoc, "p09_heap_free", freeHeap / 1000.0f);
  if (heapSize) {
    webUI.addJson(jsonDoc, "p09_esp_heap_usage", (heapSize - freeHeap) * 100.0f / heapSize);
  } else {
    webUI.addJson(jsonDoc, "p09_esp_heap_usage", "--");
  }
  webUI.addJson(jsonDoc, "p09_esp_maxallocheap", ESP.getMaxAllocHeap() / 1000.0f);
  webUI.addJson(jsonDoc, "p09_esp_minfreeheap", ESP.getMinFreeHeap() / 1000.0f);

  // Uptime and restart reason
  char uptimeStr[64];
  getUptime(uptimeStr, sizeof(uptimeStr));
  webUI.addJson(jsonDoc, "p09_uptime", uptimeStr);

  // actual date and time
  webUI.addJson(jsonDoc, "p12_ntp_date", EspStrUtil::getDateStringWeb());
  webUI.addJson(jsonDoc, "p12_ntp_time", EspStrUtil::getTimeString());

  // KM271 Status
  webUI.addJson(jsonDoc, "p09_km271_logmode", km271GetLogMode() ? WEB_TXT::CONNECTED[config.lang] : WEB_TXT::NOT_CONNECTED[config.lang]);
  webUI.addJson(jsonDoc, "p09_km271_rx", EspStrUtil::formatBytes(km271GetRxBytes()));
  webUI.addJson(jsonDoc, "p09_km271_tx", EspStrUtil::formatBytes(km271GetTxBytes()));

  // A positive chart status is sent only after a matching temperature snapshot.
  // Reuse the regular system update; no extra history packets or timer needed.
  chartSnapshotValid &= km271ChartValidity();
  webUI.addJson(jsonDoc, "p01_chart_valid", chartSnapshotValid);

  webUI.wsUpdateWebJSON(jsonDoc);
}

/**
 * *******************************************************************
 * @brief   update System informations
 * @param   none
 * @return  none
 * *******************************************************************/
void updateSystemInfoElementsStatic() {

  webUI.initJsonBuffer(jsonDoc);

  // Version informations
  webUI.addJson(jsonDoc, "p00_version", VERSION);
  webUI.addJson(jsonDoc, "p09_sw_version", VERSION);
  webUI.addJson(jsonDoc, "p00_dialog_version", VERSION);

  webUI.addJson(jsonDoc, "p09_sw_date", EspStrUtil::getBuildDateTime());

  // restart reason
  webUI.addJson(jsonDoc, "p09_restart_reason", EspSysUtil::RestartReason::get());

  webUI.wsUpdateWebJSON(jsonDoc);
}

/**
 * *******************************************************************
 * @brief   update Alarm messages of KM271
 * @param   none
 * @return  none
 * *******************************************************************/
void updateKm271AlarmElements() {

  static uint8_t previousData[4][9] = {};
  static uint8_t previousValidity = 0;
  static bool previousEnabled = false, previousConnected = false;
  static uint8_t previousLanguage = 0;
  const uint8_t validity = km271GetAlarmValidity();
  const bool connected = km271GetLogMode();
  bool changed = alarmForceUpdate || alarmInputState() != previousInput || validity != previousValidity ||
                 config.km271.use_alarmMsg != previousEnabled || connected != previousConnected || config.lang != previousLanguage;
  uint8_t data[4][9] = {};
  uint8_t received = 0;
  for (uint8_t i = 0; i < 4; ++i) {
    if (km271GetAlarmData(i, data[i])) received |= 1U << i;
  }
  // Compare bytes too: different error codes may have the same display text.
  changed = changed || memcmp(previousData, data, sizeof(data)) != 0;
  if (!changed) return;
  memcpy(previousData, data, sizeof(data));
  char text[CFG_MAX_CHAR_ALARM];

  // One bounded snapshot, also sent while the alarm tab is closed.
  // Retain cached slots on disconnect; current marks only this logging session.
  JsonDocument snapshot;
  snapshot["type"] = "km271Alarms";
  snapshot["enabled"] = config.km271.use_alarmMsg;
  snapshot["connected"] = connected;
  snapshot["current"] = validity;
  previousInput = alarmInputState();
  if (previousInput != AlarmState::Disabled) {
    JsonObject input = snapshot["input"].to<JsonObject>();
    input["state"] = static_cast<int>(previousInput);
    input["gpio"] = alarmInputPin();
    input["low"] = alarmInputActiveLow();
    input["name"] = alarmInputName(config.lang);
    if (alarmInputSince()[0]) input["since"] = alarmInputSince();
  }
  JsonArray slots = snapshot["slots"].to<JsonArray>();
  for (uint8_t i = 0; i < 4; ++i) {
    if (!(received & (1U << i))) {
      slots.add(nullptr);
      continue;
    }
    JsonObject slot = slots.add<JsonObject>();
    slot["title"] = km271GetAlarmTitle(data[i][2], config.lang);
    km271GetAlarmText(i, text, sizeof(text), config.lang);
    slot["raw"] = text;
    JsonArray fields = slot["data"].to<JsonArray>();
    for (uint8_t j = 2; j < 9; ++j) fields.add(data[i][j]);
  }
  webUI.wsUpdateWebJSON(snapshot);
  previousValidity = validity;
  previousEnabled = config.km271.use_alarmMsg;
  previousConnected = connected;
  previousLanguage = config.lang;
  alarmForceUpdate = false;
}

// Keep WebUI state labels consistent without changing MQTT payloads.
static const char *webUIConfigText(const char *text) {
  if (strcmp(text, "on") == 0) return "ON";
  if (strcmp(text, "off") == 0) return "OFF";
  if (strcmp(text, "auto") == 0) return "AUTO";
  return text;
}

/**
 * *******************************************************************
 * @brief   update status values of KM271
 * @param   none
 * @return  none
 * *******************************************************************/
void generateKm271ConfigJSON() {

  webUI.initJsonBuffer(kmCfgJsonDoc);

  // Localize WebUI values independently of the MQTT-language string cache.
  // heating circuit 1 configuration
  if (config.km271.use_hc1) {
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_frost_prot_th", pkmConfigNum->hc1_frost_protection_threshold);
    webUI.addJson(kmCfgJsonDoc, "p03_hc1_frost_th", pkmConfigStr->hc1_frost_protection_threshold);
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_summer_th", pkmConfigNum->hc1_summer_mode_threshold);
    webUI.addJson(kmCfgJsonDoc, "p03_hc1_summer_th", KM_CFG_ARRAY::SUMMER[config.lang][constrain(pkmConfigNum->hc1_summer_mode_threshold - 9, 0, 22)]);
    webUI.addJson(kmCfgJsonDoc, "p03_hc1_night_temp", pkmConfigStr->hc1_night_temp);
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_night_temp", pkmConfigNum->hc1_night_temp);
    webUI.addJson(kmCfgJsonDoc, "p03_hc1_day_temp", pkmConfigStr->hc1_day_temp);
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_day_temp", pkmConfigNum->hc1_day_temp);
    webUI.addJson(kmCfgJsonDoc, "p03_hc1_hday_temp", pkmConfigStr->hc1_holiday_temp);
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_holiday_temp", pkmConfigNum->hc1_holiday_temp);
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_opmode_night", pkmConfigNum->hc1_operation_mode == 0 ? true : false);
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_opmode_day", pkmConfigNum->hc1_operation_mode == 1 ? true : false);
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_opmode_auto", pkmConfigNum->hc1_operation_mode == 2 ? true : false);
    webUI.addJson(kmCfgJsonDoc, "p03_hc1_op_mode", webUIConfigText(KM_CFG_ARRAY::OPMODE[config.lang][constrain(pkmConfigNum->hc1_operation_mode, 0, 2)]));
    webUI.addJson(kmCfgJsonDoc, "p03_hc1_max_temp", pkmConfigStr->hc1_max_temp);
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_max_temp", pkmConfigNum->hc1_max_temp);
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_temp_offset", pkmConfigNum->hc1_temp_offset);
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_heatsys", pkmConfigNum->hc1_heating_system);
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_interp", pkmConfigNum->hc1_interpretation);
    webUI.addJson(kmCfgJsonDoc, "p03_hc1_interp", pkmConfigStr->hc1_interpretation);
    webUI.addJson(kmCfgJsonDoc, "p03_hc1_sw_on_temp", webUIConfigText(KM_CFG_ARRAY::SWITCH_ON_TEMP[config.lang][constrain(pkmConfigNum->hc1_switch_on_temperature, 0, 10)]));
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_sw_on_temp", pkmConfigNum->hc1_switch_on_temperature);
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_sw_off_th", pkmConfigNum->hc1_switch_off_threshold);
    webUI.addJson(kmCfgJsonDoc, "p03_hc1_sw_off_th", pkmConfigStr->hc1_switch_off_threshold);
    webUI.addJson(kmCfgJsonDoc, "p03_hc1_red_mode", KM_CFG_ARRAY::REDUCT_MODE[config.lang][constrain(pkmConfigNum->hc1_reduction_mode, 0, 3)]);
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_reduct_mode", pkmConfigNum->hc1_reduction_mode);
    webUI.addJson(kmCfgJsonDoc, "p03_hc1_heatsys", webUIConfigText(KM_CFG_ARRAY::HEATING_SYSTEM[config.lang][constrain(pkmConfigNum->hc1_heating_system, 0, 3)]));
    webUI.addJson(kmCfgJsonDoc, "p03_hc1_temp_offset", pkmConfigStr->hc1_temp_offset);
    webUI.addJson(kmCfgJsonDoc, "p03_hc1_remotecontrol", webUIConfigText(KM_CFG_ARRAY::ON_OFF[config.lang][constrain(pkmConfigNum->hc1_remotecontrol, 0, 1)]));
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_prg", pkmConfigNum->hc1_program);
    webUI.addJson(kmCfgJsonDoc, "p02_hc1_holiday_days", pkmConfigNum->hc1_holiday_days);
    const char *program = KM_CFG_ARRAY::HC_PROGRAM[config.lang][constrain(pkmConfigNum->hc1_program, 0, 8)];
    webUI.addJson(kmCfgJsonDoc, "p01_hc1_program", program);
  }

  // heating circuit 2 configuration
  if (config.km271.use_hc2) {
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_frost_prot_th", pkmConfigNum->hc2_frost_protection_threshold);
    webUI.addJson(kmCfgJsonDoc, "p04_hc2_frost_th", pkmConfigStr->hc2_frost_protection_threshold);
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_summer_th", pkmConfigNum->hc2_summer_mode_threshold);
    webUI.addJson(kmCfgJsonDoc, "p04_hc2_summer_th", KM_CFG_ARRAY::SUMMER[config.lang][constrain(pkmConfigNum->hc2_summer_mode_threshold - 9, 0, 22)]);
    webUI.addJson(kmCfgJsonDoc, "p04_hc2_night_temp", pkmConfigStr->hc2_night_temp);
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_night_temp", pkmConfigNum->hc2_night_temp);
    webUI.addJson(kmCfgJsonDoc, "p04_hc2_day_temp", pkmConfigStr->hc2_day_temp);
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_day_temp", pkmConfigNum->hc2_day_temp);
    webUI.addJson(kmCfgJsonDoc, "p04_hc2_hday_temp", pkmConfigStr->hc2_holiday_temp);
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_holiday_temp", pkmConfigNum->hc2_holiday_temp);
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_opmode_night", pkmConfigNum->hc2_operation_mode == 0 ? true : false);
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_opmode_day", pkmConfigNum->hc2_operation_mode == 1 ? true : false);
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_opmode_auto", pkmConfigNum->hc2_operation_mode == 2 ? true : false);
    webUI.addJson(kmCfgJsonDoc, "p04_hc2_op_mode", webUIConfigText(KM_CFG_ARRAY::OPMODE[config.lang][constrain(pkmConfigNum->hc2_operation_mode, 0, 2)]));
    webUI.addJson(kmCfgJsonDoc, "p04_hc2_max_temp", pkmConfigStr->hc2_max_temp);
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_max_limit", pkmConfigNum->hc2_heating_system == 3 ? 60 : 90);
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_max_temp", pkmConfigNum->hc2_max_temp);
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_temp_offset", pkmConfigNum->hc2_temp_offset);
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_heatsys", pkmConfigNum->hc2_heating_system);
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_interp", pkmConfigNum->hc2_interpretation);
    webUI.addJson(kmCfgJsonDoc, "p04_hc2_interp", pkmConfigStr->hc2_interpretation);
    webUI.addJson(kmCfgJsonDoc, "p04_hc2_sw_on_temp", webUIConfigText(KM_CFG_ARRAY::SWITCH_ON_TEMP[config.lang][constrain(pkmConfigNum->hc2_switch_on_temperature, 0, 10)]));
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_sw_on_temp", pkmConfigNum->hc2_switch_on_temperature);
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_sw_off_th", pkmConfigNum->hc2_switch_off_threshold);
    webUI.addJson(kmCfgJsonDoc, "p04_hc2_sw_off_th", pkmConfigStr->hc2_switch_off_threshold);
    webUI.addJson(kmCfgJsonDoc, "p04_hc2_red_mode", KM_CFG_ARRAY::REDUCT_MODE[config.lang][constrain(pkmConfigNum->hc2_reduction_mode, 0, 3)]);
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_reduct_mode", pkmConfigNum->hc2_reduction_mode);
    webUI.addJson(kmCfgJsonDoc, "p04_hc2_heatsys", webUIConfigText(KM_CFG_ARRAY::HEATING_SYSTEM[config.lang][constrain(pkmConfigNum->hc2_heating_system, 0, 3)]));
    webUI.addJson(kmCfgJsonDoc, "p04_hc2_temp_offset", pkmConfigStr->hc2_temp_offset);
    webUI.addJson(kmCfgJsonDoc, "p04_hc2_remotecontrol", webUIConfigText(KM_CFG_ARRAY::ON_OFF[config.lang][constrain(pkmConfigNum->hc2_remotecontrol, 0, 1)]));
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_prg", pkmConfigNum->hc2_program);
    webUI.addJson(kmCfgJsonDoc, "p02_hc2_holiday_days", pkmConfigNum->hc2_holiday_days);
    const char *program = KM_CFG_ARRAY::HC_PROGRAM[config.lang][constrain(pkmConfigNum->hc2_program, 0, 8)];
    webUI.addJson(kmCfgJsonDoc, "p01_hc2_program", program);
  }

  // hot-water config values
  if (config.km271.use_ww) {
    webUI.addJson(kmCfgJsonDoc, "p05_hw_prio", webUIConfigText(KM_CFG_ARRAY::ON_OFF[config.lang][constrain(pkmConfigNum->ww_priority, 0, 1)]));
    webUI.addJson(kmCfgJsonDoc, "p02_ww_temp", pkmConfigNum->ww_temp);
    webUI.addJson(kmCfgJsonDoc, "p05_hw_temp", pkmConfigStr->ww_temp);
    webUI.addJson(kmCfgJsonDoc, "p02_ww_opmode_night", pkmConfigNum->ww_operation_mode == 0 ? true : false);
    webUI.addJson(kmCfgJsonDoc, "p02_ww_opmode_day", pkmConfigNum->ww_operation_mode == 1 ? true : false);
    webUI.addJson(kmCfgJsonDoc, "p02_ww_opmode_auto", pkmConfigNum->ww_operation_mode == 2 ? true : false);
    webUI.addJson(kmCfgJsonDoc, "p05_hw_op_mode", webUIConfigText(KM_CFG_ARRAY::OPMODE[config.lang][constrain(pkmConfigNum->ww_operation_mode, 0, 2)]));
    webUI.addJson(kmCfgJsonDoc, "p05_hw_proccess", webUIConfigText(KM_CFG_ARRAY::ON_OFF[config.lang][constrain(pkmConfigNum->ww_processing, 0, 1)]));
    webUI.addJson(kmCfgJsonDoc, "p02_ww_processing", pkmConfigNum->ww_processing);
    webUI.addJson(kmCfgJsonDoc, "p02_ww_priority", pkmConfigNum->ww_priority);
    webUI.addJson(kmCfgJsonDoc, "p02_ww_circ", pkmConfigNum->ww_circulation);
    webUI.addJson(kmCfgJsonDoc, "p05_hw_circ", webUIConfigText(KM_CFG_ARRAY::CIRC_INTERVAL[config.lang][constrain(pkmConfigNum->ww_circulation, 0, 7)]));
    webUI.addJson(kmCfgJsonDoc, "history_circulation_off", pkmConfigStr->ww_circulation[0] != '\0' && pkmConfigNum->ww_circulation == 0);
  }

  // general config values
  webUI.addJson(kmCfgJsonDoc, "p07_language", KM_CFG_ARRAY::LANGUAGE[config.lang][constrain(pkmConfigNum->language, 0, 5)]);
  webUI.addJson(kmCfgJsonDoc, "p07_display", KM_CFG_ARRAY::SCREEN[config.lang][constrain(pkmConfigNum->display, 0, 3)]);
  webUI.addJson(kmCfgJsonDoc, "p07_burner_type", KM_CFG_ARRAY::BURNER_TYPE[config.lang][constrain(pkmConfigNum->burner_type - 1, 0, 2)]);
  webUI.addJson(kmCfgJsonDoc, "p06_max_boil_temp", pkmConfigStr->max_boiler_temperature);
  webUI.addJson(kmCfgJsonDoc, "p07_pump_logic_temp", pkmConfigStr->pump_logic_temp);
  webUI.addJson(kmCfgJsonDoc, "p07_exh_gas_temp_th", webUIConfigText(KM_CFG_ARRAY::EXHAUST_GAS_THRESHOLD[config.lang][constrain(pkmConfigNum->exhaust_gas_temperature_threshold - 9, 0, 41)]));
  webUI.addJson(kmCfgJsonDoc, "p07_burner_min_mod", pkmConfigStr->burner_min_modulation);
  webUI.addJson(kmCfgJsonDoc, "p07_burner_mod_run", pkmConfigStr->burner_modulation_runtime);
  webUI.addJson(kmCfgJsonDoc, "p07_building_type", KM_CFG_ARRAY::BUILDING_TYPE[config.lang][constrain(pkmConfigNum->building_type, 0, 2)]);
  snprintf(tmpMessage, sizeof(tmpMessage), "%d %s", pkmConfigNum->time_offset, MQTT_MSG::SECONDS_PER_DAY[config.lang]);
  webUI.addJson(kmCfgJsonDoc, "p07_time_offset", tmpMessage);

  // solar config values
  if (config.km271.use_solar) {

    if (pkmConfigNum->solar_operation_mode == 2) {
      snprintf(tmpMessage, sizeof(tmpMessage), "%s", WEB_TXT::AUTOMATIC[config.lang]);
      webUI.addJson(kmCfgJsonDoc, "p01_solar_opmode_icon", "i_auto");
    } else if (pkmConfigNum->solar_operation_mode == 1) {
      snprintf(tmpMessage, sizeof(tmpMessage), "%s: %s", WEB_TXT::MANUAL[config.lang], WEB_TXT::DAY[config.lang]);
      webUI.addJson(kmCfgJsonDoc, "p01_solar_opmode_icon", "i_manual");
    } else {
      snprintf(tmpMessage, sizeof(tmpMessage), "%s: %s", WEB_TXT::MANUAL[config.lang], WEB_TXT::NIGHT[config.lang]);
      webUI.addJson(kmCfgJsonDoc, "p01_solar_opmode_icon", "i_manual");
    }
    webUI.addJson(kmCfgJsonDoc, "p01_solar_opmode", tmpMessage);

    webUI.addJson(kmCfgJsonDoc, "p13_solar_enable", webUIConfigText(KM_CFG_ARRAY::ON_OFF[config.lang][constrain(pkmConfigNum->solar_activation, 0, 1)]));
    webUI.addJson(kmCfgJsonDoc, "p13_solar_opmode", webUIConfigText(KM_CFG_ARRAY::OPMODE[config.lang][constrain(pkmConfigNum->solar_operation_mode, 0, 2)]));
    webUI.addJson(kmCfgJsonDoc, "p13_solar_min", pkmConfigStr->solar_min);
    webUI.addJson(kmCfgJsonDoc, "p13_solar_max", pkmConfigStr->solar_max);
  }
}

/**
 * *******************************************************************
 * @brief   check and send if config vales has changed
 * @param   forceUpdate
 * @return  none
 * *******************************************************************/
void updateKm271ConfigElements(bool forceUpdate) {

  static uint8_t language = MAX_LANG;
  unsigned long hashKmCfgStrNew = EspStrUtil::hash(pkmConfigStr, sizeof(s_km271_config_str));
  unsigned long hashKmCfgNumNew = EspStrUtil::hash(pkmConfigNum, sizeof(s_km271_config_num));
  if ((hashKmCfgStrNew != hashKmCfgStrOld) || (hashKmCfgNumNew != hashKmCfgNumOld) || language != config.lang) {
    language = config.lang;
    hashKmCfgStrOld = hashKmCfgStrNew;
    hashKmCfgNumOld = hashKmCfgNumNew;
    generateKm271ConfigJSON();
    webUI.wsUpdateWebJSON(kmCfgJsonDoc);
  } else if (forceUpdate) {
    webUI.wsUpdateWebJSON(kmCfgJsonDoc);
  }
}

/**
 * *******************************************************************
 * @brief   update status values of KM271
 * @param   none
 * @return  none
 * *******************************************************************/
void updateKm271StatusElements(bool forceUpdate) {

  webUI.initJsonBuffer(jsonDoc);

  const uint16_t chartValid = km271ChartValidity();
  const bool forceSnapshot = forceUpdate || (chartValid & ~chartSnapshotValid);

  // heating circuit 1 values
  if (config.km271.use_hc1) {
    if (forceSnapshot || (kmStatusCpy.HC1_OperatingStates_1 != pkmStatus->HC1_OperatingStates_1) ||
        (kmStatusCpy.HC1_OperatingStates_2 != pkmStatus->HC1_OperatingStates_2)) {
      kmStatusCpy.HC1_OperatingStates_1 = pkmStatus->HC1_OperatingStates_1;
      kmStatusCpy.HC1_OperatingStates_2 = pkmStatus->HC1_OperatingStates_2;

      // AUTOMATIC / MANUAL (Day/Night)
      if (bitRead(kmStatusCpy.HC1_OperatingStates_1, 2)) { // AUTOMATIC
        webUI.addJson(jsonDoc, "p01_hc1_opmode", WEB_TXT::AUTOMATIC[config.lang]);
        webUI.addJson(jsonDoc, "p01_hc1_opmode_icon", "i_auto");
      } else { // MANUAL
        webUI.addJson(jsonDoc, "p01_hc1_opmode_icon", "i_manual");
        webUI.addJson(jsonDoc, "p01_hc1_opmode",
                      bitRead(kmStatusCpy.HC1_OperatingStates_2, 1) ? WEB_TXT::MAN_DAY[config.lang] : WEB_TXT::MAN_NIGHT[config.lang]);
      }

      // Summer / Winter
      if (bitRead(kmStatusCpy.HC1_OperatingStates_1, 2)) { // AUTOMATIC
        webUI.addJson(jsonDoc, "p01_hc1_summer_winter",
                      (bitRead(kmStatusCpy.HC1_OperatingStates_2, 0) ? WEB_TXT::SUMMER[config.lang] : WEB_TXT::WINTER[config.lang]));
        webUI.addJson(jsonDoc, "p01_hc1_summer_winter_icon", (bitRead(kmStatusCpy.HC1_OperatingStates_2, 0) ? "i_summer" : "i_winter"));
      } else { // generate status from actual temperature and summer threshold
        webUI.addJson(
            jsonDoc, "p01_hc1_summer_winter",
            (kmStatusCpy.OutsideDampedTemp > pkmConfigNum->hc1_summer_mode_threshold ? WEB_TXT::SUMMER[config.lang] : WEB_TXT::WINTER[config.lang]));
        webUI.addJson(jsonDoc, "p01_hc1_summer_winter_icon",
                      (kmStatusCpy.OutsideDampedTemp > pkmConfigNum->hc1_summer_mode_threshold ? "i_summer" : "i_winter"));
      }
      webUI.addJson(jsonDoc, "p03_hc1_ov1_off_time_opt", onOffString(bitRead(kmStatusCpy.HC1_OperatingStates_1, 0)));
      webUI.addJson(jsonDoc, "p03_hc1_ov1_on_time_opt", onOffString(bitRead(kmStatusCpy.HC1_OperatingStates_1, 1)));
      webUI.addJson(jsonDoc, "p03_hc1_ov1_auto", onOffString(bitRead(kmStatusCpy.HC1_OperatingStates_1, 2)));
      webUI.addJson(jsonDoc, "p01_chart_priority", bitRead(kmStatusCpy.HC1_OperatingStates_1, 3));
      webUI.addJson(jsonDoc, "p03_hc1_ov1_ww_priority", onOffString(bitRead(kmStatusCpy.HC1_OperatingStates_1, 3)));
      webUI.addJson(jsonDoc, "p03_hc1_ov1_screed_drying", onOffString(bitRead(kmStatusCpy.HC1_OperatingStates_1, 4)));
      webUI.addJson(jsonDoc, "p03_hc1_ov1_holiday", onOffString(bitRead(kmStatusCpy.HC1_OperatingStates_1, 5)));
      webUI.addJson(jsonDoc, "p03_hc1_ov1_frost", onOffString(bitRead(kmStatusCpy.HC1_OperatingStates_1, 6)));

      // Day / Night
      webUI.addJson(jsonDoc, "p01_hc1_day_night",
                    (bitRead(kmStatusCpy.HC1_OperatingStates_2, 1) ? WEB_TXT::DAY[config.lang] : WEB_TXT::NIGHT[config.lang]));
      webUI.addJson(jsonDoc, "p01_hc1_day_night_icon", (bitRead(kmStatusCpy.HC1_OperatingStates_2, 1) ? "i_day" : "i_night"));

      webUI.addJson(jsonDoc, "p03_hc1_ov2_summer", onOffString(bitRead(kmStatusCpy.HC1_OperatingStates_2, 0)));
      webUI.addJson(jsonDoc, "p03_hc1_ov2_day", onOffString(bitRead(kmStatusCpy.HC1_OperatingStates_2, 1)));
      webUI.addJson(jsonDoc, "p03_hc1_ov2_no_con_remote", errOkString(bitRead(kmStatusCpy.HC1_OperatingStates_2, 2)));
      webUI.addJson(jsonDoc, "p03_hc1_ov2_remote_err", errOkString(bitRead(kmStatusCpy.HC1_OperatingStates_2, 3)));
      webUI.addJson(jsonDoc, "p03_hc1_ov2_fail_flow_sens", errOkString(bitRead(kmStatusCpy.HC1_OperatingStates_2, 4)));
      webUI.addJson(jsonDoc, "p03_hc1_ov2_flow_at_max", errOkString(bitRead(kmStatusCpy.HC1_OperatingStates_2, 5)));
      webUI.addJson(jsonDoc, "p03_hc1_ov2_ext_sign_in", errOkString(bitRead(kmStatusCpy.HC1_OperatingStates_2, 6)));
    }
    if (forceSnapshot || kmStatusCpy.HC1_HeatingForwardTargetTemp != pkmStatus->HC1_HeatingForwardTargetTemp) {
      kmStatusCpy.HC1_HeatingForwardTargetTemp = pkmStatus->HC1_HeatingForwardTargetTemp;
      webUI.addJson(jsonDoc, "p01_hc1_flow_set", kmStatusCpy.HC1_HeatingForwardTargetTemp);
      webUI.addJson(jsonDoc, "p03_hc1_flow_set", kmStatusCpy.HC1_HeatingForwardTargetTemp);
    }
    if (forceSnapshot || (kmStatusCpy.HC1_HeatingForwardActualTemp != pkmStatus->HC1_HeatingForwardActualTemp)) {
      kmStatusCpy.HC1_HeatingForwardActualTemp = pkmStatus->HC1_HeatingForwardActualTemp;
      webUI.addJson(jsonDoc, "p01_hc1_flow_act", kmStatusCpy.HC1_HeatingForwardActualTemp);
      webUI.addJson(jsonDoc, "p03_hc1_flow_act", kmStatusCpy.HC1_HeatingForwardActualTemp);
    }
    if (forceUpdate || kmStatusCpy.HC1_RoomTargetTemp != pkmStatus->HC1_RoomTargetTemp) {
      kmStatusCpy.HC1_RoomTargetTemp = pkmStatus->HC1_RoomTargetTemp;
      webUI.addJson(jsonDoc, "p03_hc1_room_set", kmStatusCpy.HC1_RoomTargetTemp);
    }
    if (forceUpdate || kmStatusCpy.HC1_RoomActualTemp != pkmStatus->HC1_RoomActualTemp) {
      kmStatusCpy.HC1_RoomActualTemp = pkmStatus->HC1_RoomActualTemp;
      webUI.addJson(jsonDoc, "p03_hc1_room_temp", kmStatusCpy.HC1_RoomActualTemp);
    }
    if (forceUpdate || kmStatusCpy.HC1_SwitchOnOptimizationTime != pkmStatus->HC1_SwitchOnOptimizationTime) {
      kmStatusCpy.HC1_SwitchOnOptimizationTime = pkmStatus->HC1_SwitchOnOptimizationTime;
      webUI.addJson(jsonDoc, "p03_hc1_on_time_opt_dur", kmStatusCpy.HC1_SwitchOnOptimizationTime);
    }
    if (forceUpdate || kmStatusCpy.HC1_SwitchOffOptimizationTime != pkmStatus->HC1_SwitchOffOptimizationTime) {
      kmStatusCpy.HC1_SwitchOffOptimizationTime = pkmStatus->HC1_SwitchOffOptimizationTime;
      webUI.addJson(jsonDoc, "p03_hc1_off_time_opt_dur", kmStatusCpy.HC1_SwitchOffOptimizationTime);
    }
    if (forceUpdate || kmStatusCpy.HC1_PumpPower != pkmStatus->HC1_PumpPower) {
      kmStatusCpy.HC1_PumpPower = pkmStatus->HC1_PumpPower;
      webUI.addJson(jsonDoc, "p01_hc1_pump", (kmStatusCpy.HC1_PumpPower == 0 ? WEB_TXT::OFF[config.lang] : WEB_TXT::ON[config.lang]));
      webUI.addJson(jsonDoc, "p03_hc1_pump", kmStatusCpy.HC1_PumpPower);
    }
    if (forceUpdate || kmStatusCpy.HC1_MixingValue != pkmStatus->HC1_MixingValue) {
      kmStatusCpy.HC1_MixingValue = pkmStatus->HC1_MixingValue;
      webUI.addJson(jsonDoc, "p03_hc1_mixer", kmStatusCpy.HC1_MixingValue);
    }
    if (forceUpdate || kmStatusCpy.HC1_HeatingCurvePlus10 != pkmStatus->HC1_HeatingCurvePlus10) {
      kmStatusCpy.HC1_HeatingCurvePlus10 = pkmStatus->HC1_HeatingCurvePlus10;
      webUI.addJson(jsonDoc, "p03_hc1_heat_curve_10C", kmStatusCpy.HC1_HeatingCurvePlus10);
    }
    if (forceUpdate || kmStatusCpy.HC1_HeatingCurve0 != pkmStatus->HC1_HeatingCurve0) {
      kmStatusCpy.HC1_HeatingCurve0 = pkmStatus->HC1_HeatingCurve0;
      webUI.addJson(jsonDoc, "p03_hc1_heat_curve_0C", kmStatusCpy.HC1_HeatingCurve0);
    }
    if (forceUpdate || kmStatusCpy.HC1_HeatingCurveMinus10 != pkmStatus->HC1_HeatingCurveMinus10) {
      kmStatusCpy.HC1_HeatingCurveMinus10 = pkmStatus->HC1_HeatingCurveMinus10;
      webUI.addJson(jsonDoc, "p03_hc1_heat_curve_-10C", kmStatusCpy.HC1_HeatingCurveMinus10);
    }
  } // END HC1

  // heating circuit 2 values
  if (config.km271.use_hc2) {
    if (forceUpdate || (kmStatusCpy.HC2_OperatingStates_1 != pkmStatus->HC2_OperatingStates_1) ||
        (kmStatusCpy.HC2_OperatingStates_2 = pkmStatus->HC2_OperatingStates_2)) {
      kmStatusCpy.HC2_OperatingStates_1 = pkmStatus->HC2_OperatingStates_1;
      kmStatusCpy.HC2_OperatingStates_2 = pkmStatus->HC2_OperatingStates_2;

      // AUTOMATIC / MANUAL (Day/Night)
      if (bitRead(kmStatusCpy.HC2_OperatingStates_1, 2)) { // AUTOMATIC
        webUI.addJson(jsonDoc, "p01_hc2_opmode", WEB_TXT::AUTOMATIC[config.lang]);
        webUI.addJson(jsonDoc, "p01_hc2_opmode_icon", "i_auto");
      } else { // MANUAL
        webUI.addJson(jsonDoc, "p01_hc2_opmode_icon", "i_manual");
        webUI.addJson(jsonDoc, "p01_hc2_opmode",
                      bitRead(kmStatusCpy.HC2_OperatingStates_2, 1) ? WEB_TXT::MAN_DAY[config.lang] : WEB_TXT::MAN_NIGHT[config.lang]);
      }

      // Summer / Winter
      if (bitRead(kmStatusCpy.HC2_OperatingStates_1, 2)) { // AUTOMATIC
        webUI.addJson(jsonDoc, "p01_hc2_summer_winter",
                      (bitRead(kmStatusCpy.HC2_OperatingStates_2, 0) ? WEB_TXT::SUMMER[config.lang] : WEB_TXT::WINTER[config.lang]));
        webUI.addJson(jsonDoc, "p01_hc2_summer_winter_icon", (bitRead(kmStatusCpy.HC2_OperatingStates_2, 0) ? "i_summer" : "i_winter"));
      } else { // generate status from actual temperature and summer threshold
        webUI.addJson(
            jsonDoc, "p01_hc2_summer_winter",
            (kmStatusCpy.OutsideDampedTemp > pkmConfigNum->hc2_summer_mode_threshold ? WEB_TXT::SUMMER[config.lang] : WEB_TXT::WINTER[config.lang]));
        webUI.addJson(jsonDoc, "p01_hc2_summer_winter_icon",
                      (kmStatusCpy.OutsideDampedTemp > pkmConfigNum->hc2_summer_mode_threshold ? "i_summer" : "i_winter"));
      }

      webUI.addJson(jsonDoc, "p04_hc2_ov1_off_time_opt", onOffString(bitRead(kmStatusCpy.HC2_OperatingStates_1, 0)));
      webUI.addJson(jsonDoc, "p04_hc2_ov1_on_time_opt", onOffString(bitRead(kmStatusCpy.HC2_OperatingStates_1, 1)));
      webUI.addJson(jsonDoc, "p04_hc2_ov1_auto", onOffString(bitRead(kmStatusCpy.HC2_OperatingStates_1, 2)));
      webUI.addJson(jsonDoc, "p04_hc2_ov1_ww_priority", onOffString(bitRead(kmStatusCpy.HC2_OperatingStates_1, 3)));
      webUI.addJson(jsonDoc, "p04_hc2_ov1_screed_drying", onOffString(bitRead(kmStatusCpy.HC2_OperatingStates_1, 4)));
      webUI.addJson(jsonDoc, "p04_hc2_ov1_holiday", onOffString(bitRead(kmStatusCpy.HC2_OperatingStates_1, 5)));
      webUI.addJson(jsonDoc, "p04_hc2_ov1_frost", onOffString(bitRead(kmStatusCpy.HC2_OperatingStates_1, 6)));

      // Day / Night
      webUI.addJson(jsonDoc, "p01_hc2_day_night",
                    (bitRead(kmStatusCpy.HC2_OperatingStates_2, 1) ? WEB_TXT::DAY[config.lang] : WEB_TXT::NIGHT[config.lang]));
      webUI.addJson(jsonDoc, "p01_hc2_day_night_icon", (bitRead(kmStatusCpy.HC2_OperatingStates_2, 1) ? "i_day" : "i_night"));

      webUI.addJson(jsonDoc, "p04_hc2_ov2_summer", onOffString(bitRead(kmStatusCpy.HC2_OperatingStates_2, 0)));
      webUI.addJson(jsonDoc, "p04_hc2_ov2_day", onOffString(bitRead(kmStatusCpy.HC2_OperatingStates_2, 1)));
      webUI.addJson(jsonDoc, "p04_hc2_ov2_no_con_remote", errOkString(bitRead(kmStatusCpy.HC2_OperatingStates_2, 2)));
      webUI.addJson(jsonDoc, "p04_hc2_ov2_remote_err", errOkString(bitRead(kmStatusCpy.HC2_OperatingStates_2, 3)));
      webUI.addJson(jsonDoc, "p04_hc2_ov2_fail_flow_sens", errOkString(bitRead(kmStatusCpy.HC2_OperatingStates_2, 4)));
      webUI.addJson(jsonDoc, "p04_hc2_ov2_flow_at_max", errOkString(bitRead(kmStatusCpy.HC2_OperatingStates_2, 5)));
      webUI.addJson(jsonDoc, "p04_hc2_ov2_ext_sign_in", errOkString(bitRead(kmStatusCpy.HC2_OperatingStates_2, 6)));
    }
    if (forceSnapshot || kmStatusCpy.HC2_HeatingForwardTargetTemp != pkmStatus->HC2_HeatingForwardTargetTemp) {
      kmStatusCpy.HC2_HeatingForwardTargetTemp = pkmStatus->HC2_HeatingForwardTargetTemp;
      webUI.addJson(jsonDoc, "p01_hc2_flow_set", kmStatusCpy.HC2_HeatingForwardTargetTemp);
      webUI.addJson(jsonDoc, "p04_hc2_flow_set", kmStatusCpy.HC2_HeatingForwardTargetTemp);
    }
    if (forceSnapshot || kmStatusCpy.HC2_HeatingForwardActualTemp != pkmStatus->HC2_HeatingForwardActualTemp) {
      kmStatusCpy.HC2_HeatingForwardActualTemp = pkmStatus->HC2_HeatingForwardActualTemp;
      webUI.addJson(jsonDoc, "p01_hc2_flow_act", kmStatusCpy.HC2_HeatingForwardActualTemp);
      webUI.addJson(jsonDoc, "p04_hc2_flow_act", kmStatusCpy.HC2_HeatingForwardActualTemp);
    }
    if (forceUpdate || kmStatusCpy.HC2_RoomTargetTemp != pkmStatus->HC2_RoomTargetTemp) {
      kmStatusCpy.HC2_RoomTargetTemp = pkmStatus->HC2_RoomTargetTemp;
      webUI.addJson(jsonDoc, "p04_hc2_room_set", kmStatusCpy.HC2_RoomTargetTemp);
    }
    if (forceUpdate || kmStatusCpy.HC2_RoomActualTemp != pkmStatus->HC2_RoomActualTemp) {
      kmStatusCpy.HC2_RoomActualTemp = pkmStatus->HC2_RoomActualTemp;
      webUI.addJson(jsonDoc, "p04_hc2_room_temp", kmStatusCpy.HC2_RoomActualTemp);
    }
    if (forceUpdate || kmStatusCpy.HC2_SwitchOnOptimizationTime != pkmStatus->HC2_SwitchOnOptimizationTime) {
      kmStatusCpy.HC2_SwitchOnOptimizationTime = pkmStatus->HC2_SwitchOnOptimizationTime;
      webUI.addJson(jsonDoc, "p04_hc2_on_time_opt_dur", kmStatusCpy.HC2_SwitchOnOptimizationTime);
    }
    if (forceUpdate || kmStatusCpy.HC2_SwitchOffOptimizationTime != pkmStatus->HC2_SwitchOffOptimizationTime) {
      kmStatusCpy.HC2_SwitchOffOptimizationTime = pkmStatus->HC2_SwitchOffOptimizationTime;
      webUI.addJson(jsonDoc, "p04_hc2_off_time_opt_dur", kmStatusCpy.HC2_SwitchOffOptimizationTime);
    }
    if (forceUpdate || kmStatusCpy.HC2_PumpPower != pkmStatus->HC2_PumpPower) {
      kmStatusCpy.HC2_PumpPower = pkmStatus->HC2_PumpPower;
      webUI.addJson(jsonDoc, "p01_hc2_pump", (kmStatusCpy.HC2_PumpPower == 0 ? WEB_TXT::OFF[config.lang] : WEB_TXT::ON[config.lang]));
      webUI.addJson(jsonDoc, "p04_hc2_pump", kmStatusCpy.HC2_PumpPower);
    }
    if (forceUpdate || kmStatusCpy.HC2_MixingValue != pkmStatus->HC2_MixingValue) {
      kmStatusCpy.HC2_MixingValue = pkmStatus->HC2_MixingValue;
      webUI.addJson(jsonDoc, "p04_hc2_mixer", kmStatusCpy.HC2_MixingValue);
    }
    if (forceUpdate || kmStatusCpy.HC2_HeatingCurvePlus10 != pkmStatus->HC2_HeatingCurvePlus10) {
      kmStatusCpy.HC2_HeatingCurvePlus10 = pkmStatus->HC2_HeatingCurvePlus10;
      webUI.addJson(jsonDoc, "p04_hc2_heat_curve_10C", kmStatusCpy.HC2_HeatingCurvePlus10);
    }
    if (forceUpdate || kmStatusCpy.HC2_HeatingCurve0 != pkmStatus->HC2_HeatingCurve0) {
      kmStatusCpy.HC2_HeatingCurve0 = pkmStatus->HC2_HeatingCurve0;
      webUI.addJson(jsonDoc, "p04_hc2_heat_curve_0C", kmStatusCpy.HC2_HeatingCurve0);
    }
    if (forceUpdate || kmStatusCpy.HC2_HeatingCurveMinus10 != pkmStatus->HC2_HeatingCurveMinus10) {
      kmStatusCpy.HC2_HeatingCurveMinus10 = pkmStatus->HC2_HeatingCurveMinus10;
      webUI.addJson(jsonDoc, "p04_hc2_heat_curve_-10C", kmStatusCpy.HC2_HeatingCurveMinus10);
    }
  } // END HC2

  // hot-water values
  if (config.km271.use_ww) {
    const uint8_t operatingStates1 = pkmStatus->HotWaterOperatingStates_1;
    const uint8_t operatingStates2 = pkmStatus->HotWaterOperatingStates_2;
    const bool automatic = bitRead(operatingStates1, 0);
    const bool day = bitRead(operatingStates2, 5);
    if (forceUpdate || automatic != bitRead(kmStatusCpy.HotWaterOperatingStates_1, 0) ||
        day != bitRead(kmStatusCpy.HotWaterOperatingStates_2, 5)) {
      const char *mode = automatic ? WEB_TXT::AUTOMATIC[config.lang] : (day ? WEB_TXT::MAN_DAY[config.lang] : WEB_TXT::MAN_NIGHT[config.lang]);
      webUI.addJson(jsonDoc, "p01_ww_opmode", mode);
      webUI.addJson(jsonDoc, "p01_ww_opmode_icon", automatic ? "i_auto" : "i_manual");
    }

    if (forceUpdate || kmStatusCpy.HotWaterOperatingStates_1 != operatingStates1) {
      kmStatusCpy.HotWaterOperatingStates_1 = operatingStates1;
      webUI.addJson(jsonDoc, "p05_hw_ov1_auto", onOffString(bitRead(kmStatusCpy.HotWaterOperatingStates_1, 0)));
      webUI.addJson(jsonDoc, "p05_hw_ov1_disinfect", onOffString(bitRead(kmStatusCpy.HotWaterOperatingStates_1, 1)));
      webUI.addJson(jsonDoc, "p05_hw_ov1_reload", onOffString(bitRead(kmStatusCpy.HotWaterOperatingStates_1, 2)));
      webUI.addJson(jsonDoc, "p05_hw_ov1_holiday", onOffString(bitRead(kmStatusCpy.HotWaterOperatingStates_1, 3)));
      webUI.addJson(jsonDoc, "p05_hw_ov1_err_disinfect", errOkString(bitRead(kmStatusCpy.HotWaterOperatingStates_1, 4)));
      webUI.addJson(jsonDoc, "p05_hw_ov1_err_sensor", errOkString(bitRead(kmStatusCpy.HotWaterOperatingStates_1, 5)));
      webUI.addJson(jsonDoc, "p05_hw_ov1_stays_cold", errOkString(bitRead(kmStatusCpy.HotWaterOperatingStates_1, 6)));
      webUI.addJson(jsonDoc, "p05_hw_ov1_err_anode", errOkString(bitRead(kmStatusCpy.HotWaterOperatingStates_1, 7)));
    }
    if (forceUpdate || kmStatusCpy.HotWaterOperatingStates_2 != operatingStates2) {
      kmStatusCpy.HotWaterOperatingStates_2 = operatingStates2;
      webUI.addJson(jsonDoc, "p05_hw_ov2_load", onOffString(bitRead(kmStatusCpy.HotWaterOperatingStates_2, 0)));
      webUI.addJson(jsonDoc, "p05_hw_ov2_manual", onOffString(bitRead(kmStatusCpy.HotWaterOperatingStates_2, 1)));
      webUI.addJson(jsonDoc, "p05_hw_ov2_reload", onOffString(bitRead(kmStatusCpy.HotWaterOperatingStates_2, 2)));
      webUI.addJson(jsonDoc, "p05_hw_ov2_off_time_opt_dur", onOffString(bitRead(kmStatusCpy.HotWaterOperatingStates_2, 3)));
      webUI.addJson(jsonDoc, "p05_hw_ov2_on_time_opt_dur", onOffString(bitRead(kmStatusCpy.HotWaterOperatingStates_2, 4)));
      webUI.addJson(jsonDoc, "p05_hw_ov2_day", onOffString(bitRead(kmStatusCpy.HotWaterOperatingStates_2, 5)));
      webUI.addJson(jsonDoc, "p05_hw_ov2_hot", onOffString(bitRead(kmStatusCpy.HotWaterOperatingStates_2, 6)));
      webUI.addJson(jsonDoc, "p05_hw_ov2_prio", onOffString(bitRead(kmStatusCpy.HotWaterOperatingStates_2, 7)));
    }
    if (forceSnapshot || (kmStatusCpy.HotWaterTargetTemp != pkmStatus->HotWaterTargetTemp)) {
      kmStatusCpy.HotWaterTargetTemp = pkmStatus->HotWaterTargetTemp;
      snprintf(tmpMessage, sizeof(tmpMessage), "%hhu °C", kmStatusCpy.HotWaterTargetTemp);
      webUI.addJson(jsonDoc, "p05_hw_set_temp", tmpMessage);
      webUI.addJson(jsonDoc, "p01_ww_temp_set", kmStatusCpy.HotWaterTargetTemp);
    }
    if (forceSnapshot || (kmStatusCpy.HotWaterActualTemp != pkmStatus->HotWaterActualTemp)) {
      kmStatusCpy.HotWaterActualTemp = pkmStatus->HotWaterActualTemp;
      snprintf(tmpMessage, sizeof(tmpMessage), "%hhu °C", kmStatusCpy.HotWaterActualTemp);
      webUI.addJson(jsonDoc, "p05_hw_act_temp", tmpMessage);
      webUI.addJson(jsonDoc, "p01_ww_temp_act", kmStatusCpy.HotWaterActualTemp);
    }
    if (forceUpdate || kmStatusCpy.HotWaterOptimizationTime != pkmStatus->HotWaterOptimizationTime) {
      kmStatusCpy.HotWaterOptimizationTime = pkmStatus->HotWaterOptimizationTime;
      webUI.addJson(jsonDoc, "p05_hw_on_time_opt_dur", onOffString(kmStatusCpy.HotWaterOptimizationTime));
    }
    if (forceUpdate || kmStatusCpy.HotWaterPumpStates != pkmStatus->HotWaterPumpStates) {
      kmStatusCpy.HotWaterPumpStates = pkmStatus->HotWaterPumpStates;
      webUI.addJson(jsonDoc, "p05_hw_pump_type_charge", onOffString(bitRead(kmStatusCpy.HotWaterPumpStates, 0)));
      webUI.addJson(jsonDoc, "p05_hw_pump_type_circ", onOffString(bitRead(kmStatusCpy.HotWaterPumpStates, 1)));
      webUI.addJson(jsonDoc, "p05_hw_pump_type_gwater_solar", onOffString(bitRead(kmStatusCpy.HotWaterPumpStates, 2)));
    }
  } // END HotWater

  // general values
  if (forceSnapshot || kmStatusCpy.BoilerForwardTargetTemp != pkmStatus->BoilerForwardTargetTemp) {
    kmStatusCpy.BoilerForwardTargetTemp = pkmStatus->BoilerForwardTargetTemp;
    webUI.addJson(jsonDoc, "p06_boil_set", kmStatusCpy.BoilerForwardTargetTemp);
    webUI.addJson(jsonDoc, "p01_burner_temp_set", kmStatusCpy.BoilerForwardTargetTemp);
  }
  if (forceSnapshot || kmStatusCpy.BoilerForwardActualTemp != pkmStatus->BoilerForwardActualTemp) {
    kmStatusCpy.BoilerForwardActualTemp = pkmStatus->BoilerForwardActualTemp;
    webUI.addJson(jsonDoc, "p06_boil_temp", kmStatusCpy.BoilerForwardActualTemp);
    webUI.addJson(jsonDoc, "p01_burner_temp_act", kmStatusCpy.BoilerForwardActualTemp);
  }
  if (forceUpdate || kmStatusCpy.BurnerSwitchOnTemp != pkmStatus->BurnerSwitchOnTemp) {
    kmStatusCpy.BurnerSwitchOnTemp = pkmStatus->BurnerSwitchOnTemp;
    webUI.addJson(jsonDoc, "p06_boil_sw_on_temp", kmStatusCpy.BurnerSwitchOnTemp);
  }
  if (forceUpdate || kmStatusCpy.BurnerSwitchOffTemp != pkmStatus->BurnerSwitchOffTemp) {
    kmStatusCpy.BurnerSwitchOffTemp = pkmStatus->BurnerSwitchOffTemp;
    webUI.addJson(jsonDoc, "p06_boil_sw_off_temp", kmStatusCpy.BurnerSwitchOffTemp);
  }
  if (forceUpdate || kmStatusCpy.BoilerIntegral_1 != pkmStatus->BoilerIntegral_1) {
    kmStatusCpy.BoilerIntegral_1 = pkmStatus->BoilerIntegral_1;
  }
  if (forceUpdate || kmStatusCpy.BoilerIntegral_2 != pkmStatus->BoilerIntegral_2) {
    kmStatusCpy.BoilerIntegral_2 = pkmStatus->BoilerIntegral_2;
  }
  if (forceUpdate || kmStatusCpy.BoilerErrorStates != pkmStatus->BoilerErrorStates) {
    kmStatusCpy.BoilerErrorStates = pkmStatus->BoilerErrorStates;

    webUI.addJson(jsonDoc, "p06_boil_fail_burner", errOkString(bitRead(kmStatusCpy.BoilerErrorStates, 0)));
    webUI.addJson(jsonDoc, "p06_boil_fail_boiler_sens", errOkString(bitRead(kmStatusCpy.BoilerErrorStates, 1)));
    webUI.addJson(jsonDoc, "p06_boil_fail_aux_sens", errOkString(bitRead(kmStatusCpy.BoilerErrorStates, 2)));
    webUI.addJson(jsonDoc, "p06_boil_fail_boiler_cold", errOkString(bitRead(kmStatusCpy.BoilerErrorStates, 3)));
    webUI.addJson(jsonDoc, "p06_boil_fail_exh_gas_sens", errOkString(bitRead(kmStatusCpy.BoilerErrorStates, 4)));
    webUI.addJson(jsonDoc, "p06_boil_fail_exh_gas_over_limit", errOkString(bitRead(kmStatusCpy.BoilerErrorStates, 5)));
    webUI.addJson(jsonDoc, "p06_boil_fail_safety_chain", errOkString(bitRead(kmStatusCpy.BoilerErrorStates, 6)));
    webUI.addJson(jsonDoc, "p06_boil_fail_ext", errOkString(bitRead(kmStatusCpy.BoilerErrorStates, 7)));
  }
  if (forceUpdate || kmStatusCpy.BoilerOperatingStates != pkmStatus->BoilerOperatingStates) {
    kmStatusCpy.BoilerOperatingStates = pkmStatus->BoilerOperatingStates;

    webUI.addJson(jsonDoc, "p06_boil_state_exh_gas_test", onOffString(bitRead(kmStatusCpy.BoilerOperatingStates, 0)));
    webUI.addJson(jsonDoc, "p06_boil_s_stage1", onOffString(bitRead(kmStatusCpy.BoilerOperatingStates, 1)));
    webUI.addJson(jsonDoc, "p06_boil_st_boiler_prot", onOffString(bitRead(kmStatusCpy.BoilerOperatingStates, 2)));
    webUI.addJson(jsonDoc, "p06_boil_s_active", onOffString(bitRead(kmStatusCpy.BoilerOperatingStates, 3)));
    webUI.addJson(jsonDoc, "p06_boil_s_perf_free", onOffString(bitRead(kmStatusCpy.BoilerOperatingStates, 4)));
    webUI.addJson(jsonDoc, "p06_boil_s_perf_high", onOffString(bitRead(kmStatusCpy.BoilerOperatingStates, 5)));
    webUI.addJson(jsonDoc, "p06_boil_s_stage2", onOffString(bitRead(kmStatusCpy.BoilerOperatingStates, 6)));
  }
  if (forceSnapshot || kmStatusCpy.BurnerStates != pkmStatus->BurnerStates) {
    kmStatusCpy.BurnerStates = pkmStatus->BurnerStates;
    webUI.addJson(jsonDoc, "p01_chart_burner", kmStatusCpy.BurnerStates != 0 ? 1 : 0);
    webUI.addJson(jsonDoc, "p01_burner", (kmStatusCpy.BurnerStates == 0) ? WEB_TXT::OFF[config.lang] : WEB_TXT::ON[config.lang]);
    webUI.addJson(jsonDoc, "p06_burn_ctrl", KM_CFG_ARRAY::BURNER_STATE[config.lang][constrain(kmStatusCpy.BurnerStates, 0, 4)]);
  }
  if (forceUpdate || kmStatusCpy.ExhaustTemp != pkmStatus->ExhaustTemp) {
    kmStatusCpy.ExhaustTemp = pkmStatus->ExhaustTemp;
    webUI.addJson(jsonDoc, "p07_exh_gas_temp", kmStatusCpy.ExhaustTemp);
  }
  if (forceUpdate || kmStatusCpy.BurnerOperatingDuration_2 != pkmStatus->BurnerOperatingDuration_2) {
    kmStatusCpy.BurnerOperatingDuration_2 = pkmStatus->BurnerOperatingDuration_2;
  }
  if (forceUpdate || kmStatusCpy.BurnerOperatingDuration_1 != pkmStatus->BurnerOperatingDuration_1) {
    kmStatusCpy.BurnerOperatingDuration_1 = pkmStatus->BurnerOperatingDuration_1;
  }
  if (forceUpdate || kmStatusCpy.BurnerOperatingDuration_0 != pkmStatus->BurnerOperatingDuration_0) {
    kmStatusCpy.BurnerOperatingDuration_0 = pkmStatus->BurnerOperatingDuration_0;
  }
  if (forceUpdate || kmStatusCpy.BurnerOperatingDuration_Sum != pkmStatus->BurnerOperatingDuration_Sum) {
    kmStatusCpy.BurnerOperatingDuration_Sum = pkmStatus->BurnerOperatingDuration_Sum;
    timeComponents burnerRuntime = convertMinutes(kmStatusCpy.BurnerOperatingDuration_Sum);
    webUI.addJson(jsonDoc, "p06_burn_run_years", burnerRuntime.years);
    webUI.addJson(jsonDoc, "p06_burn_run_days", burnerRuntime.days);
    webUI.addJson(jsonDoc, "p06_burn_run_hours", burnerRuntime.hours);
    webUI.addJson(jsonDoc, "p06_burn_run_min", burnerRuntime.minutes);
  }
  if (forceUpdate || kmStatusCpy.BurnerCalcOilConsumption != pkmStatus->BurnerCalcOilConsumption) {
    kmStatusCpy.BurnerCalcOilConsumption = pkmStatus->BurnerCalcOilConsumption;
    // is handled somewhere else
  }
  if (forceSnapshot || kmStatusCpy.OutsideTemp != pkmStatus->OutsideTemp) {
    kmStatusCpy.OutsideTemp = pkmStatus->OutsideTemp;
    webUI.addJson(jsonDoc, "p07_out_temp", kmStatusCpy.OutsideTemp);
    webUI.addJson(jsonDoc, "p01_temp_out_act", kmStatusCpy.OutsideTemp);
  }
  if (forceSnapshot || kmStatusCpy.OutsideDampedTemp != pkmStatus->OutsideDampedTemp) {
    kmStatusCpy.OutsideDampedTemp = pkmStatus->OutsideDampedTemp;
    webUI.addJson(jsonDoc, "p07_out_temp_damped", kmStatusCpy.OutsideDampedTemp);
    webUI.addJson(jsonDoc, "p01_temp_out_dmp", kmStatusCpy.OutsideDampedTemp);
  }
  if (forceUpdate || kmStatusCpy.ControllerVersionMain != pkmStatus->ControllerVersionMain) {
    kmStatusCpy.ControllerVersionMain = pkmStatus->ControllerVersionMain;
    snprintf(tmpMessage, sizeof(tmpMessage), "%i.%i", kmStatusCpy.ControllerVersionMain, kmStatusCpy.ControllerVersionSub);
    webUI.addJson(jsonDoc, "p09_logamatic_version", tmpMessage);
  }
  if (forceUpdate || kmStatusCpy.ControllerVersionSub != pkmStatus->ControllerVersionSub) {
    kmStatusCpy.ControllerVersionSub = pkmStatus->ControllerVersionSub;
    snprintf(tmpMessage, sizeof(tmpMessage), "%i.%i", kmStatusCpy.ControllerVersionMain, kmStatusCpy.ControllerVersionSub);
    webUI.addJson(jsonDoc, "p09_logamatic_version", tmpMessage);
  }
  if (forceUpdate || kmStatusCpy.Modul != pkmStatus->Modul) {
    kmStatusCpy.Modul = pkmStatus->Modul;
    webUI.addJson(jsonDoc, "p09_logamatic_modul", kmStatusCpy.Modul);
  }
  if (forceUpdate || kmStatusCpy.ERR_Alarmstatus != pkmStatus->ERR_Alarmstatus) {
    kmStatusCpy.ERR_Alarmstatus = pkmStatus->ERR_Alarmstatus;
  }

  if (config.km271.use_solar) {

    if (forceUpdate || kmStatusCpy.SolarLoad != pkmStatus->SolarLoad) {
      kmStatusCpy.SolarLoad = pkmStatus->SolarLoad;
      webUI.addJson(jsonDoc, "p13_solar_load", (kmStatusCpy.SolarLoad == 0) ? WEB_TXT::OFF[config.lang] : WEB_TXT::ON[config.lang]);
    }

    if (forceSnapshot || kmStatusCpy.SolarWW != pkmStatus->SolarWW) {
      kmStatusCpy.SolarWW = pkmStatus->SolarWW;
      webUI.addJson(jsonDoc, "p01_solar_ww", kmStatusCpy.SolarWW);
      webUI.addJson(jsonDoc, "p13_solar_ww", kmStatusCpy.SolarWW);
    }

    if (forceSnapshot || kmStatusCpy.SolarCollector != pkmStatus->SolarCollector) {
      kmStatusCpy.SolarCollector = pkmStatus->SolarCollector;
      webUI.addJson(jsonDoc, "p01_solar_collector", kmStatusCpy.SolarCollector);
      webUI.addJson(jsonDoc, "p13_solar_collector", kmStatusCpy.SolarCollector);
    }

    if (forceUpdate || kmStatusCpy.SolarOperatingDuration_Sum != pkmStatus->SolarOperatingDuration_Sum) {
      kmStatusCpy.SolarOperatingDuration_Sum = pkmStatus->SolarOperatingDuration_Sum;
      timeComponents solarRuntime = convertMinutes(kmStatusCpy.SolarOperatingDuration_Sum);
      webUI.addJson(jsonDoc, "p13_solar_run_years", solarRuntime.years);
      webUI.addJson(jsonDoc, "p13_solar_run_days", solarRuntime.days);
      webUI.addJson(jsonDoc, "p13_solar_run_hours", solarRuntime.hours);
      webUI.addJson(jsonDoc, "p13_solar_run_min", solarRuntime.minutes);
    }

    if (forceUpdate || kmStatusCpy.Solar9147 != pkmStatus->Solar9147) {
      kmStatusCpy.Solar9147 = pkmStatus->Solar9147;
      webUI.addJson(jsonDoc, "p13_solar_9147", kmStatusCpy.Solar9147);
    }
  }

  // Keep readiness and the first valid values in the same WebSocket message.
  if (forceUpdate || chartValid != chartSnapshotValid) {
    webUI.addJson(jsonDoc, "p01_chart_valid", chartValid);
  }
  chartSnapshotValid = chartValid;

  // check if something is to send
  if (webUI.dataInJsonBuffer()) {
    webUI.wsUpdateWebJSON(jsonDoc);
  }
}
/**
 * *******************************************************************
 * @brief   callback function for OTA progress
 * @param   none
 * @return  none
 * *******************************************************************/
void otaProgressCallback(int progress) {
  if (otaProgessTimer.cycleTrigger(1000)) {
    webUI.wsSendHeartbeat();
    webUI.wsUpdateWebText("p11_git_progress", progress, false);
  }
}

/**
 * *******************************************************************
 * @brief   initiate GitHub version check
 * @param   none
 * @return  none
 * *******************************************************************/
bool startCheckGitHubVersion;
static bool gitReleaseReady = false;
void requestGitHubVersion() {
  if (ota.isActive()) return;
  gitReleaseReady = false;
  startCheckGitHubVersion = true;
}
void processGitHubVersion() {
  if (startCheckGitHubVersion && !ota.isActive()) {
    startCheckGitHubVersion = false;
    gitReleaseReady = false;
    ghFreeRelease(ghLatestRelease);
    ghReleaseInfo = {};
    webUI.wsUpdateWebText("p11_git_state", "checking", false);
    if (ghGetLatestRelease(&ghLatestRelease, &ghReleaseInfo)) {
      webUI.wsUpdateWebText("p00_dialog_git_version", ghReleaseInfo.tag, false);
      webUI.wsUpdateWebHref("p00_dialog_git_version", ghReleaseInfo.url);
      const bool different = strcmp(ghReleaseInfo.tag, VERSION) != 0;
      gitReleaseReady = different && (ghReleaseInfo.asset[0] != '\0');
      webUI.wsUpdateWebText("p11_git_state", !different ? "current" : gitReleaseReady ? "ready" : "noasset", false);
      if (!gitReleaseReady) ghFreeRelease(ghLatestRelease);
    } else {
      webUI.wsUpdateWebText("p00_dialog_git_version", "—", false);
      webUI.wsUpdateWebText("p11_git_state", "error", false);
      ghFreeRelease(ghLatestRelease);
    }
  }
}

/**
 * *******************************************************************
 * @brief   initiate GitHub version OTA update
 * @param   none
 * @return  none
 * *******************************************************************/
bool startGitHubUpdate;
void requestGitHubUpdate() {
  if (gitReleaseReady && !startCheckGitHubVersion && !ota.isActive()) startGitHubUpdate = true;
}
void processGitHubUpdate() {
  if (startGitHubUpdate && !ota.isActive()) {
    startGitHubUpdate = false;
    if (!gitReleaseReady) return;
    gitReleaseReady = false;
    ghSetProgressCallback(otaProgressCallback);
    webUI.wsUpdateWebText("p11_git_progress", 0L, false);
    webUI.wsUpdateWebText("p11_git_state", "updating", false);
    ota.setActive(true);
    wdt.disable();
    int result = ghStartOtaUpdate(ghLatestRelease, ghReleaseInfo.asset);
    if (result == OTA_SUCCESS) {
      webUI.wsUpdateWebText("p11_git_progress", 100L, false);
      webUI.wsUpdateWebText("p11_git_state", "done", false);
      webUI.wsUpdateWebDialog("ota_update_done_dialog", "open");
      ESP_LOGI(TAG, "GitHub OTA-Update successful");
    } else {
      char errMsg[32];
      switch (result) {
      case OTA_NULL_URL:
        strcpy(errMsg, "URL is NULL");
        break;
      case OTA_CONNECT_ERROR:
        strcpy(errMsg, "Connection error");
        break;
      case OTA_BEGIN_ERROR:
        strcpy(errMsg, "Begin error");
        break;
      case OTA_WRITE_ERROR:
        strcpy(errMsg, "Write error");
        break;
      case OTA_END_ERROR:
        strcpy(errMsg, "End error");
        break;
      default:
        strcpy(errMsg, "Unknown error");
        break;
      }
      webUI.wsUpdateWebText("p00_ota_upd_err", errMsg, false);
      webUI.wsUpdateWebText("p11_git_state", "failed", false);
      webUI.wsUpdateWebDialog("ota_update_failed_dialog", "open");
      ESP_LOGE(TAG, "GitHub OTA-Update failed: %s", errMsg);
    }
    ghFreeRelease(ghLatestRelease);
    ota.setActive(false);
    wdt.enable();
  }
}

/**
 * *******************************************************************
 * @brief   cyclic update of webUI elements
 * @param   none
 * @return  none
 * *******************************************************************/
static void updateKm271Timers() {
  static uint32_t session = 0, revisions[2] = {}, requests[2] = {};
  static uint16_t validity[2] = {};
  static KmTimerWriteState states[2] = {};
  static bool connected = false, busy = false, enabled[2] = {}, simulation = false;
  const bool live = km271GetLogMode(), pending = km271TimersBusy();
  const bool active[2] = {config.km271.use_hc1, config.km271.use_hc2};
  bool changed = timerForceUpdate || session != km271TimerSession() || connected != live || busy != pending || simulation != config.sim.enable;
  for (uint8_t i = 0; i < 2; ++i) {
    const auto &s = km271GetTimers(i);
    changed |= revisions[i] != s.revision || requests[i] != s.request || validity[i] != s.valid || states[i] != s.state || enabled[i] != active[i];
  }
  if (!changed) return;
  JsonDocument snapshot;
  snapshot["type"] = "km271Timers";
  snapshot["session"] = km271TimerSession();
  snapshot["connected"] = live;
  snapshot["busy"] = pending;
  snapshot["demo"] = config.sim.enable;
  JsonArray circuits = snapshot["circuits"].to<JsonArray>();
  for (uint8_t i = 0; i < 2; ++i) {
    const auto &s = km271GetTimers(i);
    JsonObject circuit = circuits.add<JsonObject>();
    circuit["hc"] = i + 1;
    circuit["enabled"] = active[i];
    circuit["valid"] = s.valid;
    circuit["revision"] = s.revision;
    circuit["request"] = s.request;
    circuit["state"] = static_cast<uint8_t>(s.state);
    JsonArray raw = circuit["raw"].to<JsonArray>();
    for (uint8_t byte : s.raw) raw.add(byte);
    revisions[i] = s.revision; requests[i] = s.request; validity[i] = s.valid;
    states[i] = s.state; enabled[i] = active[i];
  }
  session = km271TimerSession(); connected = live; busy = pending; simulation = config.sim.enable;
  timerForceUpdate = false;
  webUI.wsUpdateWebJSON(snapshot);
}

void webUIupdates() {
  // Compare tiny metadata only; send raw points on changes/reconnect, not a timer poll.
  updateKm271Timers();

  // check if new version is available
  processGitHubVersion();
  // perform GitHub update
  processGitHubUpdate();

  if (!ota.isActive()) {
    webUpdateLog();
    if (alarmForceUpdate || previousInput != alarmInputState()) updateKm271AlarmElements();
  }

  // ON-BROWSER-REFRESH: refresh ALL elements - do this step by step not to stress the connection
  if (refreshTimerAll.cycleTrigger(WEBUI_FAST_REFRESH_TIME_MS) && refreshRequest && !ota.isActive()) {
    switch (UpdateCntRefresh) {
    case 0:
      updateSystemInfoElementsStatic(); // update static informations (≈ 200 Bytes)
      break;
    case 1:
      updateKm271ConfigElements(true); // force send all "Config" elements as one big JSON update ( ≈ 4 kB)
      break;
    case 2:
      updateKm271StatusElements(true); // send all "Status" elements as one big JSON update (≈ 4 kB)
      refreshRequest = false;
      break;
    default:
      UpdateCntRefresh = -1;
      break;
    }
    UpdateCntRefresh = (UpdateCntRefresh + 1) % 3;
  }

  // CYCLIC: update SINGLE elemets every x seconds - do this step by step not to stress the connection
  if (refreshTimerSingle.cycleTrigger(WEBUI_SLOW_REFRESH_TIME_MS) && !refreshRequest && !ota.isActive()) {

    switch (UpdateCntSlow) {
    case 0:
      updateSystemInfoElements(); // refresh all "System" elements as one big JSON update (≈ 570 Bytes)
      break;
    case 1:
      updateOilmeterElements(false); // check oilmeter and refresh if changed
      break;
    case 2:
      updateSensorElements(false); // send update of sensor elements
      break;
    case 3:
      if (!km271GetRefreshState()) {
        updateKm271ConfigElements(false); // check and send if Km271 config values has changed (≈ 4 kB)
      }
      break;
    case 4:
      updateKm271AlarmElements(); // Include unknown/partial state during a Logamatic refresh.
      break;
    case 5:
      if (!km271GetRefreshState()) {
        updateKm271StatusElements(false); // check if one or more "Status" elements have changed
      }
      break;
    default:
      UpdateCntSlow = -1;
      break;
    }
    UpdateCntSlow = (UpdateCntSlow + 1) % 6;
  }

  // show refresh layer - KM271 is receiving new data
  if (km271GetRefreshState() && !km271RefreshActiveOld) {
    webUI.wsUpdateWebHideElement("refreshBar", false);
    km271RefreshActiveOld = true;
  } else if (!km271GetRefreshState() && km271RefreshActiveOld) {
    km271RefreshActiveOld = false;
    webUI.wsUpdateWebHideElement("refreshBar", true);
  }
}
