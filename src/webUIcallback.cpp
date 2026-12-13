
#include <basics.h>
#include <WiFiMgn.h>
#include <km271.h>
#include <language.h>
#include <message.h>
#include <oilmeter.h>
#include <simulation.h>
#include <webUI.h>
#include <webUIupdates.h>
#include <cerrno>
#include <climits>
#include <cmath>

static tm dti;
static const char *TAG = "WEB"; // LOG TAG

// All heating and hot-water inputs share ID matching and payload parsing.
static bool processWebConfigCommand(const char *elementId, const char *value) {
  struct ConfigInput {
    const char *id;
    e_km271_sendCmd command;
    bool fractional;
    int fixedValue; // -1 reads the payload; operation-mode buttons supply 0..2.
  };
  static const ConfigInput inputs[] = {
    // Heating circuit 1
    {"p02_hc1_opmode_night", KM271_SENDCMD_HC1_OPMODE, false, 0},
    {"p02_hc1_opmode_day", KM271_SENDCMD_HC1_OPMODE, false, 1},
    {"p02_hc1_opmode_auto", KM271_SENDCMD_HC1_OPMODE, false, 2},
    {"p02_hc1_prg", KM271_SENDCMD_HC1_PROGRAMM, false, -1},
    {"p02_hc1_heatsys", KM271_SENDCMD_HC1_HEATING_SYSTEM, false, -1},
    {"p02_hc1_reduct_mode", KM271_SENDCMD_HC1_REDUCTION_MODE, false, -1},
    {"p02_hc1_interp", KM271_SENDCMD_HC1_DESIGN_TEMP, false, -1},
    {"p02_hc1_max_temp", KM271_SENDCMD_HC1_MAX_TEMP, false, -1},
    {"p02_hc1_temp_offset", KM271_SENDCMD_HC1_TEMP_OFFSET, true, -1},
    {"p02_hc1_sw_off_th", KM271_SENDCMD_HC1_SWITCH_OFF_THRESHOLD, false, -1},
    {"p02_hc1_day_temp", KM271_SENDCMD_HC1_DAY_SETPOINT, true, -1},
    {"p02_hc1_night_temp", KM271_SENDCMD_HC1_NIGHT_SETPOINT, true, -1},
    {"p02_hc1_holiday_temp", KM271_SENDCMD_HC1_HOLIDAY_SETPOINT, true, -1},
    {"p02_hc1_summer_th", KM271_SENDCMD_HC1_SUMMER, false, -1},
    {"p02_hc1_frost_prot_th", KM271_SENDCMD_HC1_FROST, false, -1},
    {"p02_hc1_holiday_days", KM271_SENDCMD_HC1_HOLIDAYS, false, -1},
    {"p02_hc1_sw_on_temp", KM271_SENDCMD_HC1_SWITCH_ON_TEMP, false, -1},
    // Heating circuit 2
    {"p02_hc2_opmode_night", KM271_SENDCMD_HC2_OPMODE, false, 0},
    {"p02_hc2_opmode_day", KM271_SENDCMD_HC2_OPMODE, false, 1},
    {"p02_hc2_opmode_auto", KM271_SENDCMD_HC2_OPMODE, false, 2},
    {"p02_hc2_prg", KM271_SENDCMD_HC2_PROGRAMM, false, -1},
    {"p02_hc2_heatsys", KM271_SENDCMD_HC2_HEATING_SYSTEM, false, -1},
    {"p02_hc2_reduct_mode", KM271_SENDCMD_HC2_REDUCTION_MODE, false, -1},
    {"p02_hc2_interp", KM271_SENDCMD_HC2_DESIGN_TEMP, false, -1},
    {"p02_hc2_max_temp", KM271_SENDCMD_HC2_MAX_TEMP, false, -1},
    {"p02_hc2_temp_offset", KM271_SENDCMD_HC2_TEMP_OFFSET, true, -1},
    {"p02_hc2_sw_off_th", KM271_SENDCMD_HC2_SWITCH_OFF_THRESHOLD, false, -1},
    {"p02_hc2_day_temp", KM271_SENDCMD_HC2_DAY_SETPOINT, true, -1},
    {"p02_hc2_night_temp", KM271_SENDCMD_HC2_NIGHT_SETPOINT, true, -1},
    {"p02_hc2_holiday_temp", KM271_SENDCMD_HC2_HOLIDAY_SETPOINT, true, -1},
    {"p02_hc2_summer_th", KM271_SENDCMD_HC2_SUMMER, false, -1},
    {"p02_hc2_frost_prot_th", KM271_SENDCMD_HC2_FROST, false, -1},
    {"p02_hc2_holiday_days", KM271_SENDCMD_HC2_HOLIDAYS, false, -1},
    {"p02_hc2_sw_on_temp", KM271_SENDCMD_HC2_SWITCH_ON_TEMP, false, -1},
    // Hot water
    {"p02_ww_opmode_night", KM271_SENDCMD_WW_OPMODE, false, 0},
    {"p02_ww_opmode_day", KM271_SENDCMD_WW_OPMODE, false, 1},
    {"p02_ww_opmode_auto", KM271_SENDCMD_WW_OPMODE, false, 2},
    {"p02_ww_temp", KM271_SENDCMD_WW_SETPOINT, false, -1},
    {"p02_ww_circ", KM271_SENDCMD_WW_PUMP_CYCLES, false, -1},
    {"p02_ww_processing", KM271_SENDCMD_WW_PROCESSING, false, -1},
    {"p02_ww_priority", KM271_SENDCMD_WW_PRIORITY, false, -1},
  };
  for (const auto &input : inputs) {
    if (strcmp(elementId, input.id) != 0) {
      continue;
    }
    if (input.fixedValue >= 0) {
      km271sendCmd(input.command, input.fixedValue);
      return true;
    }
    char *end = nullptr;
    errno = 0;
    const float number = strtof(value, &end);
    if (end == value || *end != '\0' || errno == ERANGE || !std::isfinite(number)) {
      km271Msg(KM_TYP_MESSAGE, "invalid configuration value", "");
    } else if (input.fractional) {
      km271sendCmdFlt(input.command, number);
    } else if (static_cast<double>(number) >= INT_MIN && static_cast<double>(number) <= INT_MAX &&
               number == static_cast<int>(number)) {
      km271sendCmd(input.command, static_cast<int>(number));
    } else {
      km271Msg(KM_TYP_MESSAGE, "invalid configuration value", "");
    }
    return true;
  }
  return false;
}

static void timerCommand(const char *value) {
  JsonDocument input, reply;
  reply["type"] = "km271TimerReply";
  const char *error = "timer_invalid";
  if (!deserializeJson(input, value) && input["id"].is<uint32_t>()) {
    reply["id"] = input["id"];
    reply["hc"] = input["hc"];
    const char *op = input["op"] | "";
    const bool add = !strcmp(op, "add"), remove = !strcmp(op, "remove");
    if (input["hc"].is<unsigned>() && input["hc"].as<unsigned>() >= 1 && input["hc"].as<unsigned>() <= 2 &&
        input["session"].is<uint32_t>() && input["revision"].is<uint32_t>() &&
        (add || remove || !strcmp(op, "edit")) &&
        (add || (input["on"].is<unsigned>() && input["off"].is<unsigned>() &&
                 input["on"].as<unsigned>() < 42 && input["off"].as<unsigned>() < 42)) &&
        (remove || (input["days"].is<unsigned>() && input["days"].as<unsigned>() <= 127 &&
                    input["from"].is<unsigned>() && input["from"].as<unsigned>() < 1440 &&
                    input["to"].is<unsigned>() && input["to"].as<unsigned>() <= 1440 && input["next"].is<bool>()))) {
      Km271Timers::Change change;
      change.add = add; change.remove = remove;
      change.on = input["on"] | 0; change.off = input["off"] | 0;
      change.days = input["days"] | 0; change.from = input["from"] | 0;
      change.to = input["to"] | 0; change.next = input["next"] | false;
      error = config.sim.enable ? "timer_demo" : km271WriteTimers(input["hc"].as<unsigned>() - 1,
          input["session"], input["revision"], input["id"], change);
    }
  }
  if (error) reply["error"] = error;
  else reply["accepted"] = true;
  webUI.wsUpdateWebJSON(reply);
}

/**
 * *******************************************************************
 * @brief   callback function for web elements
 * @param   elementID
 * @param   value
 * @return  none
 * *******************************************************************/
void webCallback(const char *elementId, const char *value) {

  ESP_LOGD(TAG, "Received - Element ID: %s", elementId);

  if (webUI.handleConfigFileCommand(elementId, value)) return;
  if (!strcmp(elementId, "timer_write")) { timerCommand(value); return; }

  // ------------------------------------------------------------------
  // GitHub / Version
  // ------------------------------------------------------------------

  // Github Check Version
  if (strcmp(elementId, "check_git_version") == 0 || strcmp(elementId, "p11_check_git_btn") == 0) {
    requestGitHubVersion();
  }
  // Github Update
  if (strcmp(elementId, "p00_update_btn") == 0) {
    requestGitHubUpdate();
  }
  // OTA-Confirm
  if (strcmp(elementId, "p00_ota_confirm_btn") == 0) {
    webUI.wsUpdateWebDialog("ota_update_done_dialog", "close");
    EspSysUtil::RestartReason::saveLocal("ota update");
    cmdStoreOilmeter();
    yield();
    delay(1000);
    yield();
    ESP.restart();
  }

  if (processWebConfigCommand(elementId, value)) return;

  // Set new Oilcounter value
  if (strcmp(elementId, "p02_oilmeter_set_cmd") == 0) {
    cmdSetOilmeter(strtol(value, NULL, 10));
  }

  // WiFi
  if (strcmp(elementId, "p12_wifi_ssid_scan_cmd") == 0) {
    requestWiFiSsidScan();
  }
  if (strcmp(elementId, "p12_wifi_ap_scan_cmd") == 0) {
    requestWiFiApScan(value);
  }
  if (strcmp(elementId, "cfg_wifi_bssid") == 0) {
    if (!setWiFiBssid(value)) {
      webUI.wsUpdateWebText("cfg_wifi_bssid", config.wifi.bssid, true);
    }
  }
  if (strcmp(elementId, "cfg_wifi_hostname") == 0) {
    snprintf(config.wifi.hostname, sizeof(config.wifi.hostname), "%s", value);
  }
  if (strcmp(elementId, "cfg_wifi_ssid") == 0) {
    if (strcmp(config.wifi.ssid, value) != 0) {
      setWiFiBssid("");
      webUI.wsUpdateWebText("cfg_wifi_bssid", "", true);
    }
    snprintf(config.wifi.ssid, sizeof(config.wifi.ssid), "%s", value);
  }
  if (strcmp(elementId, "cfg_wifi_password") == 0) {
    snprintf(config.wifi.password, sizeof(config.wifi.password), "%s", value);
  }
  if (strcmp(elementId, "cfg_wifi_power_save") == 0) {
    config.wifi.power_save = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_wifi_static_ip") == 0) {
    config.wifi.static_ip = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_wifi_ipaddress") == 0) {
    snprintf(config.wifi.ipaddress, sizeof(config.wifi.ipaddress), "%s", value);
  }
  if (strcmp(elementId, "cfg_wifi_subnet") == 0) {
    snprintf(config.wifi.subnet, sizeof(config.wifi.subnet), "%s", value);
  }
  if (strcmp(elementId, "cfg_wifi_gateway") == 0) {
    snprintf(config.wifi.gateway, sizeof(config.wifi.gateway), "%s", value);
  }
  if (strcmp(elementId, "cfg_wifi_dns") == 0) {
    snprintf(config.wifi.dns, sizeof(config.wifi.dns), "%s", value);
  }

  // Ethernet
  if (strcmp(elementId, "cfg_eth_enable") == 0) {
    config.eth.enable = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_eth_phy_type") == 0) {
    config.eth.phy_type = constrain((int)strtoul(value, NULL, 10), ETH_SEL_W5500, ETH_SEL_MAX);
  }
  if (strcmp(elementId, "cfg_eth_phy_addr") == 0) {
    config.eth.phy_addr = constrain((int)strtol(value, NULL, 10), -1, 31);
  }
  if (strcmp(elementId, "cfg_eth_gpio_mdc") == 0) {
    config.eth.gpio_mdc = strtol(value, NULL, 10);
  }
  if (strcmp(elementId, "cfg_eth_gpio_mdio") == 0) {
    config.eth.gpio_mdio = strtol(value, NULL, 10);
  }
  if (strcmp(elementId, "cfg_eth_gpio_power") == 0) {
    config.eth.gpio_power = strtol(value, NULL, 10);
  }
  if (strcmp(elementId, "cfg_eth_spi_mhz") == 0) {
    config.eth.spi_mhz = constrain((int)strtol(value, NULL, 10), 1, 80);
  }
  if (strcmp(elementId, "cfg_eth_clk_mode") == 0) {
    config.eth.clk_mode = constrain((int)strtol(value, NULL, 10), -1, 3);
  }
  if (strcmp(elementId, "cfg_eth_hostname") == 0) {
    snprintf(config.eth.hostname, sizeof(config.eth.hostname), "%s", value);
  }
  if (strcmp(elementId, "cfg_eth_gpio_sck") == 0) {
    config.eth.gpio_sck = strtoul(value, NULL, 10);
  }
  if (strcmp(elementId, "cfg_eth_gpio_mosi") == 0) {
    config.eth.gpio_mosi = strtoul(value, NULL, 10);
  }
  if (strcmp(elementId, "cfg_eth_gpio_miso") == 0) {
    config.eth.gpio_miso = strtoul(value, NULL, 10);
  }
  if (strcmp(elementId, "cfg_eth_gpio_cs") == 0) {
    config.eth.gpio_cs = strtoul(value, NULL, 10);
  }
  if (strcmp(elementId, "cfg_eth_gpio_irq") == 0) {
    config.eth.gpio_irq = strtoul(value, NULL, 10);
  }
  if (strcmp(elementId, "cfg_eth_gpio_rst") == 0) {
    config.eth.gpio_rst = strtoul(value, NULL, 10);
  }
  if (strcmp(elementId, "cfg_eth_lvl_shift_en") == 0) {
    config.eth.lvl_shift_en = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_eth_gpio_lvl_shift") == 0) {
    config.eth.gpio_lvl_shift = strtoul(value, NULL, 10);
  }
  if (strcmp(elementId, "cfg_eth_static_ip") == 0) {
    config.eth.static_ip = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_eth_ipaddress") == 0) {
    snprintf(config.eth.ipaddress, sizeof(config.eth.ipaddress), "%s", value);
  }
  if (strcmp(elementId, "cfg_eth_subnet") == 0) {
    snprintf(config.eth.subnet, sizeof(config.eth.subnet), "%s", value);
  }
  if (strcmp(elementId, "cfg_eth_gateway") == 0) {
    snprintf(config.eth.gateway, sizeof(config.eth.gateway), "%s", value);
  }
  if (strcmp(elementId, "cfg_eth_dns") == 0) {
    snprintf(config.eth.dns, sizeof(config.eth.dns), "%s", value);
  }

  // Authentication
  if (strcmp(elementId, "cfg_auth_enable") == 0) {
    bool enable = EspStrUtil::stringToBool(value);
    if (enable && (!config.auth.user[0] || !config.auth.password[0])) {
      webUI.wsShowInfoMsg(config.lang == 0 ? "Zuerst WebUI-Benutzername und Passwort eingeben." : "Enter the WebUI username and password first.");
      webUI.wsUpdateWebState("cfg_auth_enable", false);
      return;
    }
    config.auth.enable = enable;
    applyWebAccessSettings();
  }
  if (strcmp(elementId, "cfg_auth_user") == 0) {
    if ((config.auth.enable && value[0] == '\0') || strlen(value) >= 64) return;
    snprintf(config.auth.user, sizeof(config.auth.user), "%s", value);
    applyWebAccessSettings();
  }
  if (strcmp(elementId, "cfg_auth_password") == 0) {
    if ((config.auth.enable && value[0] == '\0') || strlen(value) >= 64) return;
    snprintf(config.auth.password, sizeof(config.auth.password), "%s", value);
    applyWebAccessSettings();
  }

  if (strcmp(elementId, "cfg_service_password") == 0) {
    if (strlen(value) >= sizeof(config.service.password)) return;
    snprintf(config.service.password, sizeof(config.service.password), "%s", value);
  }
  if (strcmp(elementId, "cfg_service_telnet_enable") == 0) {
    config.service.telnet_enable = EspStrUtil::stringToBool(value);
  }

  // NTP-Server
  if (strcmp(elementId, "cfg_ntp_enable") == 0) {
    config.ntp.enable = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_ntp_server") == 0) {
    snprintf(config.ntp.server, sizeof(config.ntp.server), "%s", value);
  }
  if (strcmp(elementId, "cfg_ntp_tz") == 0) {
    snprintf(config.ntp.tz, sizeof(config.ntp.tz), "%s", value);
  }

  // set manual date for Logamatic
  if (strcmp(elementId, "p12_dti_date") == 0) {
    char tmp1[12] = {'\0'};
    char tmp2[12] = {'\0'};
    /* ---------------- INFO ---------------------------------
    dti.tm_year + 1900  // years since 1900
    dti.tm_mon + 1      // January = 0 (!)
    dti.tm_mday         // day of month
    dti.tm_hour         // hours since midnight  0-23
    dti.tm_min          // minutes after the hour  0-59
    dti.tm_sec          // seconds after the minute  0-61*
    dti.tm_wday         // days since Sunday 0-6
    dti.tm_isdst        // Daylight Saving Time flag
    --------------------------------------------------------- */
    // get date
    strncpy(tmp1, value, sizeof(tmp1));
    // extract year
    memset(tmp2, 0, sizeof(tmp2));
    strncpy(tmp2, tmp1, 4);
    dti.tm_year = atoi(tmp2) - 1900;
    // extract month
    memset(tmp2, 0, sizeof(tmp2));
    strncpy(tmp2, tmp1 + 5, 2);
    dti.tm_mon = atoi(tmp2) - 1;
    // extract day
    memset(tmp2, 0, sizeof(tmp2));
    strncpy(tmp2, tmp1 + 8, 2);
    dti.tm_mday = atoi(tmp2);
    // calculate day of week
    int d = dti.tm_mday;        // Day     1-31
    int m = dti.tm_mon + 1;     // Month   1-12
    int y = dti.tm_year + 1900; // Year    2022
    dti.tm_wday = (d += m < 3 ? y-- : y - 2,
                   23 * m / 9 + d + 4 + y / 4 - y / 100 + y / 400) % 7; // calculate day of week
  }
  // get time
  if (strcmp(elementId, "p12_dti_time") == 0) {
    char tmp1[12] = {'\0'};
    char tmp2[12] = {'\0'};
    strncpy(tmp1, value, sizeof(tmp1));
    // extract hour
    memset(tmp2, 0, sizeof(tmp2));
    strncpy(tmp2, tmp1, 2);
    dti.tm_hour = atoi(tmp2);
    // extract minutes
    memset(tmp2, 0, sizeof(tmp2));
    strncpy(tmp2, tmp1 + 3, 2);
    dti.tm_min = atoi(tmp2);
  }
  // set date and time on Logamatic
  if (strcmp(elementId, "p12_dti_btn") == 0) {
    km271SetDateTimeDTI(dti);
    // TODO: check
  }
  if (strcmp(elementId, "cfg_ntp_auto_sync") == 0) {
    config.ntp.auto_sync = EspStrUtil::stringToBool(value);
  }

  // MQTT
  if (strcmp(elementId, "p12_mqtt_test_btn") == 0) {
    mqttReconnect();
    if (mqttIsReconnecting()) {
      webUI.wsUpdateWebText("p12_mqtt_connection", WEB_TXT::CONNECTING[config.lang], true);
      webUI.wsUpdateWebText("p12_mqtt_connection_state", "connecting", false);
      webUI.wsUpdateWebText("p09_mqtt_connection", WEB_TXT::CONNECTING[config.lang], false);
    }
  }
  if (strcmp(elementId, "cfg_mqtt_enable") == 0) {
    config.mqtt.enable = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_mqtt_config_retain") == 0) {
    config.mqtt.config_retain = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_mqtt_server") == 0) {
    snprintf(config.mqtt.server, sizeof(config.mqtt.server), "%s", value);
  }
  if (strcmp(elementId, "cfg_mqtt_port") == 0) {
    config.mqtt.port = strtoul(value, NULL, 10);
  }
  if (strcmp(elementId, "cfg_mqtt_topic") == 0) {
    snprintf(config.mqtt.topic, sizeof(config.mqtt.topic), "%s", value);
  }
  if (strcmp(elementId, "cfg_mqtt_user") == 0) {
    snprintf(config.mqtt.user, sizeof(config.mqtt.user), "%s", value);
  }
  if (strcmp(elementId, "cfg_mqtt_password") == 0) {
    snprintf(config.mqtt.password, sizeof(config.mqtt.password), "%s", value);
  }
  if (strcmp(elementId, "cfg_mqtt_language") == 0) {
    // clamp: this indexes fixed-size [MAX_LANG] text arrays throughout
    // km271.cpp/mqtt.cpp/telnet.cpp - an out-of-range value here previously
    // caused an out-of-bounds read of a garbage const char* on the next
    // decode, i.e. a likely crash from any client able to reach the (by
    // default unauthenticated) web UI.
    config.mqtt.lang = constrain((int)strtoul(value, NULL, 10), 0, MAX_LANG - 1);
  }
  if (strcmp(elementId, "cfg_mqtt_cyclic_send") == 0) {
    config.mqtt.cyclicSendMin = strtoul(value, NULL, 10);
  }
  if (strcmp(elementId, "cfg_mqtt_ha_enable") == 0) {
    config.mqtt.ha_enable = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_mqtt_ha_topic") == 0) {
    snprintf(config.mqtt.ha_topic, sizeof(config.mqtt.ha_topic), "%s", value);
  }
  if (strcmp(elementId, "cfg_mqtt_ha_device") == 0) {
    snprintf(config.mqtt.ha_device, sizeof(config.mqtt.ha_device), "%s", value);
  }

  // Pushover
  if (strcmp(elementId, "cfg_pushover_enable") == 0) {
    config.pushover.enable = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_pushover_token") == 0) {
    snprintf(config.pushover.token, sizeof(config.pushover.token), "%s", value);
  }
  if (strcmp(elementId, "cfg_pushover_user_key") == 0) {
    snprintf(config.pushover.user_key, sizeof(config.pushover.user_key), "%s", value);
  }
  if (strcmp(elementId, "cfg_pushover_filter") == 0) {
    config.pushover.filter = strtoul(value, NULL, 10);
  }
  if (strcmp(elementId, "p12_pushover_test_msg_cmd") == 0) {
    addPushoverMsg(value);
  }

  // Logamatic
  if (strcmp(elementId, "cfg_km271_use_hc1") == 0) {
    config.km271.use_hc1 = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_km271_use_hc2") == 0) {
    config.km271.use_hc2 = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_km271_use_ww") == 0) {
    config.km271.use_ww = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_km271_use_solar") == 0) {
    config.km271.use_solar = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_km271_use_alarmMsg") == 0) {
    config.km271.use_alarmMsg = EspStrUtil::stringToBool(value);
  }

  // Hardware
  // predefined gpio settings
  if (strcmp(elementId, "p12_boards") == 0) {

    switch (strtoul(value, NULL, 10)) {

    case 1: // generic ESP32
      config.gpio.km271_RX = 16;
      config.gpio.km271_TX = 17;
      config.gpio.led_wifi = 21;
      config.gpio.led_heartbeat = -1;
      config.gpio.led_logmode = -1;
      config.gpio.led_oilcounter = -1;
      config.gpio.trigger_oilcounter = -1;
      break;

    case 2: // KM271-WiFi v0.0.5
      config.gpio.km271_RX = 4;
      config.gpio.km271_TX = 2;
      config.gpio.led_wifi = 21;
      config.gpio.led_heartbeat = 22;
      config.gpio.led_logmode = 23;
      config.gpio.led_oilcounter = -1;
      config.gpio.trigger_oilcounter = -1;
      break;

    case 3: // KM271-WiFi v0.0.6 through v1.x
      config.gpio.km271_RX = 4;
      config.gpio.km271_TX = 2;
      config.gpio.led_wifi = 21;
      config.gpio.led_heartbeat = 22;
      config.gpio.led_logmode = 17;
      config.gpio.led_oilcounter = -1;
      config.gpio.trigger_oilcounter = -1;
      break;

    case 4: // KM271-WiFi v2.0 (ESP32-S3)
      config.gpio.km271_RX = 18;
      config.gpio.km271_TX = 17;
      config.gpio.led_wifi = 21;
      config.gpio.led_heartbeat = 38;
      config.gpio.led_logmode = 39;
      config.gpio.led_oilcounter = -1;
      config.gpio.trigger_oilcounter = -1;
      break;
    }
    updateGpioSettings();
    configGPIO();
  }
  if (strcmp(elementId, "cfg_gpio_km271_RX") == 0) {
    config.gpio.km271_RX = strtoul(value, NULL, 10);
  }
  if (strcmp(elementId, "cfg_gpio_km271_TX") == 0) {
    config.gpio.km271_TX = strtoul(value, NULL, 10);
  }
  if (strcmp(elementId, "cfg_gpio_led_heartbeat") == 0) {
    config.gpio.led_heartbeat = strtoul(value, NULL, 10);
    configGPIO();
  }
  if (strcmp(elementId, "cfg_gpio_led_logmode") == 0) {
    config.gpio.led_logmode = strtoul(value, NULL, 10);
    configGPIO();
  }
  if (strcmp(elementId, "cfg_gpio_led_wifi") == 0) {
    config.gpio.led_wifi = strtoul(value, NULL, 10);
    configGPIO();
  }
  if (strcmp(elementId, "cfg_gpio_led_oilcounter") == 0) {
    config.gpio.led_oilcounter = strtoul(value, NULL, 10);
    configGPIO();
  }
  if (strcmp(elementId, "cfg_gpio_trigger_oilcounter") == 0) {
    config.gpio.trigger_oilcounter = strtoul(value, NULL, 10);
    configGPIO();
  }

  // Oil-Meter
  if (strcmp(elementId, "cfg_oilmeter_use_hardware_meter") == 0) {
    config.oilmeter.use_hardware_meter = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_oilmeter_use_virtual_meter") == 0) {
    config.oilmeter.use_virtual_meter = EspStrUtil::stringToBool(value);
    km271calcBurnerCalcOilConsumption();
  }
  if (strcmp(elementId, "cfg_oilmeter_consumption_kg_h") == 0) {
    config.oilmeter.consumption_kg_h = strtof(value, NULL);
    km271calcBurnerCalcOilConsumption();
  }
  if (strcmp(elementId, "cfg_oilmeter_oil_density_kg_l") == 0) {
    config.oilmeter.oil_density_kg_l = strtof(value, NULL);
    km271calcBurnerCalcOilConsumption();
  }
  if (strcmp(elementId, "cfg_oilmeter_pulse_per_liter") == 0) {
    config.oilmeter.pulse_per_liter = strtoul(value, NULL, 10);
  }
  if (strcmp(elementId, "cfg_oilmeter_virt_calc_offset") == 0) {
    config.oilmeter.virt_calc_offset = strtod(value, NULL);
    km271calcBurnerCalcOilConsumption();
  }
  if (strcmp(elementId, "cfg_oilmeter_debounce_time") == 0) {
    config.oilmeter.debounce_time = strtoul(value, NULL, 10);
  }

  // Optional Sensor
  if (strcmp(elementId, "cfg_sensor_ch1_enable") == 0) {
    config.sensor.ch1_enable = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_sensor_ch1_name") == 0) {
    snprintf(config.sensor.ch1_name, sizeof(config.sensor.ch1_name), "%s", value);
  }
  if (strcmp(elementId, "cfg_sensor_ch1_description") == 0) {
    snprintf(config.sensor.ch1_description, sizeof(config.sensor.ch1_description), "%s", value);
  }
  if (strcmp(elementId, "cfg_sensor_ch1_gpio") == 0) {
    config.sensor.ch1_gpio = strtoul(value, NULL, 10);
  }
  if (strcmp(elementId, "cfg_sensor_ch2_enable") == 0) {
    config.sensor.ch2_enable = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "cfg_sensor_ch2_name") == 0) {
    snprintf(config.sensor.ch2_name, sizeof(config.sensor.ch2_name), "%s", value);
  }
  if (strcmp(elementId, "cfg_sensor_ch2_description") == 0) {
    snprintf(config.sensor.ch2_description, sizeof(config.sensor.ch2_description), "%s", value);
  }
  if (strcmp(elementId, "cfg_sensor_ch2_gpio") == 0) {
    config.sensor.ch2_gpio = strtoul(value, NULL, 10);
  }

  // Language
  if (strcmp(elementId, "cfg_lang") == 0) {
    config.lang = constrain((int)strtoul(value, NULL, 10), 0, MAX_LANG - 1); // see cfg_mqtt_language above
    updateAllElements();
  }

  // Restart (and save)
  if (strcmp(elementId, "restartAction") == 0) {
    EspSysUtil::RestartReason::saveLocal("webUI command");
    configSaveToFile();
    delay(500);
    cmdStoreOilmeter();
    delay(500);
    ESP.restart();
  }

  // Logger
  if (strcmp(elementId, "cfg_logger_enable") == 0) {
    config.log.enable = EspStrUtil::stringToBool(value);
  }
  if (strcmp(elementId, "p10_logger_type") == 0) {
    if (strtoul(value, NULL, 10) == 0) {
      webSetLogType(SYSLOG);
    } else {
      webSetLogType(KMLOG);
    }
    webUI.wsUpdateWebLog("", "clr_log"); // clear log
  }
  if (strcmp(elementId, "cfg_logger_filter") == 0) {
    // indexes LOG_FILTER[][6] - clamp like cfg_lang above, otherwise a crafted
    // WebSocket frame leaves the device one log write away from a wild read
    config.log.filter = constrain((int)strtoul(value, NULL, 10), 0, LOG_FILTER_SYSTEM);
    clearLogBuffer(KMLOG);
    webUI.wsUpdateWebLog("", "clr_log"); // clear log
  }
  if (strcmp(elementId, "cfg_logger_level") == 0) {
    config.log.level = strtoul(value, NULL, 10);
    clearLogBuffer(KMLOG);
    webUI.wsUpdateWebLog("", "clr_log"); // clear log
    setLogLevel(config.log.level);
  }
  if (strcmp(elementId, "cfg_logger_order") == 0) {
    config.log.order = strtoul(value, NULL, 10);
    webUI.wsUpdateWebLog("", "clr_log"); // clear log
    webReadLogBuffer();
  }
  if (strcmp(elementId, "p10_log_clr_btn") == 0) {
    webClearLog();
    webUI.wsUpdateWebLog("", "clr_log"); // clear log
  }
  if (strcmp(elementId, "refresh_log") == 0 || strcmp(elementId, "p10_log_refresh_btn") == 0) {
    webReadLogBuffer();
  }
  // Simulation
  if (strcmp(elementId, "cfg_sim_enable") == 0) {
    config.sim.enable = EspStrUtil::stringToBool(value);
    webUI.wsShowElementClass("simModeBar", config.sim.enable);
  }
  if (strcmp(elementId, "p12_btn_simdata") == 0) {
    startSimData();
  }
}
