#include <basics.h>
#include <alarmInput.h>
#include <language.h>
#include <message.h>
#include <mqtt.h>
#include <mqttDiscovery.h>

/* D E C L A R A T I O N S ****************************************************/
char discoveryPrefix[128];
char deviceName[32];
char statePrefix[128];
char deviceId[32];
char swVersion[32];

static muTimer cyclicTimer = muTimer();
static muTimer sendTimer = muTimer();

static bool sendMqttConfig = false;
static bool resetMqttConfig = false;
static int mqttSendCnt = 0;
static uint8_t hc2MaxTemperatureLimit = 0; // Last advertised limit; follows the received heating system.

enum OptType { OPT_NULL, OPT_OP_MODE, OPT_RED_MODE, OPT_HC_PRG, OPT_WW_CRC, OPT_SUMMER, OPT_HC1_SYSTEM, OPT_HC2_SYSTEM, OPT_ON_OFF };
enum DeviceType { TYP_TEXT, TYP_SLIDER, TYP_NUM, TYP_OPT, TYP_BTN };
enum KmType { KM_CONFIG, KM_STATUS, KM_INFO, KM_WIFI, KM_ETH, KM_ALARM, KM_INPUT, KM_DEBUG, KM_SENS, KM_OIL, KM_SYSINFO, KM_CMD_BTN };
enum ValTmpType { VAL_SPLIT, VAL_ON_OFF, VAL_ERR_OK, VAL_WW_CIRC, VAL_SUMMER_THRESHOLD };
struct DeviceConfig {
  const char *min;
  const char *max;
  const char *step;
  OptType optType;
};

/**
 * *******************************************************************
 * @brief   helper function to generate value template
 * @param   type string
 * @return  value template based on type
 * *******************************************************************/
const char *valueTmpl(ValTmpType type) {
  static char output[128];
  switch (type) {
  case VAL_SPLIT:
    snprintf(output, sizeof(output), "{{value.split(' ')[0]}}");
    break;

  case VAL_ON_OFF:
    if (config.mqtt.lang == 0) {
      snprintf(output, sizeof(output), "{{'AN' if value == '1' else 'AUS' }}");
    } else {
      snprintf(output, sizeof(output), "{{'ON' if value == '1' else 'OFF' }}");
    }
    break;

  case VAL_ERR_OK:
    if (config.mqtt.lang == 0) {
      snprintf(output, sizeof(output), "{{'FEHLER' if value == '1' else 'OK' }}");
    } else {
      snprintf(output, sizeof(output), "{{'ERROR' if value == '1' else 'OK' }}");
    }
    break;

  case VAL_WW_CIRC:
    if (config.mqtt.lang == 0) {
      snprintf(output, sizeof(output), "{%% if value == 'Aus' %%} 0 {%% elif value == 'An' %%} 7 {%% else %%} {{ value }} {%% endif %%}");
    } else {
      snprintf(output, sizeof(output), "{%% if value == 'off' %%} 0 {%% elif value == 'on' %%} 7 {%% else %%} {{ value }} {%% endif %%}");
    }
    break;

  case VAL_SUMMER_THRESHOLD:
    if (config.mqtt.lang == 0) {
      snprintf(output, sizeof(output),
               "{%% if value == 'Sommer' %%} 9 {%% elif value == 'Winter' %%} 31 {%% else %%} {{value.split(' ')[0]}} {%% endif %%}");
    } else {
      snprintf(output, sizeof(output),
               "{%% if value == 'summer' %%} 9 {%% elif value == 'winter' %%} 31 {%% else %%} {{value.split(' ')[0]}} {%% endif %%}");
    }
    break;

  default:
    break;
  }
  return output;
}

DeviceConfig textPar() { return (DeviceConfig){NULL, NULL, NULL, OPT_NULL}; }
DeviceConfig optPar(OptType optType) { return (DeviceConfig){NULL, NULL, NULL, optType}; }
DeviceConfig sliderPar(const char *min, const char *max, const char *step) { return (DeviceConfig){min, max, step, OPT_NULL}; }
DeviceConfig numPar(const char *min, const char *max, const char *step) { return (DeviceConfig){min, max, step, OPT_NULL}; }

/**
 * *******************************************************************
 * @brief   generate mqtt messages for home assistant auto discovery
 * @param   kmType
 * @param   name
 * @param   deviceClass
 * @param   component
 * @param   unit
 * @param   valueTemplate
 * @param   icon
 * @param   devType
 * @param   devCfg
 * @return  none
 * *******************************************************************/
void mqttHaConfig(KmType kmType, const char *name, const char *deviceClass, const char *component, const char *unit, const char *valueTemplate,
                  const char *icon, DeviceType devType, DeviceConfig devCfg) {

  if (strlen(discoveryPrefix) == 0 || strlen(statePrefix) == 0 || strlen(name) == 0) {
    return;
  }

  JsonDocument doc;

  char configTopic[256];
  sprintf(configTopic, "%s/%s/%s/%s/config", discoveryPrefix, component, deviceId, name);

  if (kmType == KM_INPUT && alarmInputState() == AlarmState::Disabled) {
    mqttPublish(configTopic, "", true);
    return;
  }

  char stateTopic[256];
  switch (kmType) {
  case KM_CONFIG:
    sprintf(stateTopic, "%s/config/%s", statePrefix, name);
    doc["stat_t"] = stateTopic;
    break;
  case KM_STATUS:
    sprintf(stateTopic, "%s/status/%s", statePrefix, name);
    doc["stat_t"] = stateTopic;
    break;
  case KM_SENS:
    sprintf(stateTopic, "%s/sensor/%s", statePrefix, name);
    doc["stat_t"] = stateTopic;
    break;
  case KM_OIL:
    sprintf(stateTopic, "%s/%s", statePrefix, name);
    doc["stat_t"] = stateTopic;
    break;
  case KM_WIFI:
    sprintf(stateTopic, "%s/wifi", statePrefix);
    doc["stat_t"] = stateTopic;
    break;
  case KM_ETH:
    sprintf(stateTopic, "%s/eth", statePrefix);
    doc["stat_t"] = stateTopic;
    break;
  case KM_DEBUG:
    sprintf(stateTopic, "%s/debug", statePrefix);
    doc["stat_t"] = stateTopic;
    break;
  case KM_INPUT:
  case KM_ALARM:
    sprintf(stateTopic, "%s/alarm/%s", statePrefix, name);
    doc["stat_t"] = stateTopic;
    break;
  case KM_SYSINFO:
    sprintf(stateTopic, "%s/sysinfo", statePrefix);
    doc["stat_t"] = stateTopic;
    break;
  default:
    break;
  }

  char friendlyName[64];
  EspStrUtil::replace_underscores(name, friendlyName, sizeof(friendlyName));
  doc["name"] = friendlyName;

  doc["uniq_id"] = name;
  if (kmType == KM_INPUT) {
    char id[64];
    snprintf(id, sizeof(id), "%s_external_input", deviceId);
    doc["uniq_id"] = id;
    doc["name"] = alarmInputName(config.mqtt.lang);
  }

  if (deviceClass) {
    doc["dev_cla"] = deviceClass;
  }
  if (unit) {
    doc["unit_of_meas"] = unit;
  }
  if (valueTemplate) {
    doc["val_tpl"] = valueTemplate;
  }
  if (icon) {
    doc["icon"] = icon;
  }

  // km271Msg() publishes bit states as "1"/"0", but Home Assistant's
  // binary_sensor defaults to "ON"/"OFF" - map them explicitly, otherwise
  // every binary_sensor would sit permanently at "off".
  if (strcmp(component, "binary_sensor") == 0) {
    doc["pl_on"] = "1";
    doc["pl_off"] = "0";
  }

  if (devType == TYP_BTN) {
    char cmdTopic[256];
    sprintf(cmdTopic, "%s/cmd/%s", statePrefix, name);
    doc["cmd_t"] = cmdTopic;
    doc["payload_press"] = "true";
  } else if (devType != TYP_TEXT) {
    doc["ent_cat"] = "config";
    char cmdTopic[256];
    sprintf(cmdTopic, "%s/setvalue/%s", statePrefix, name);
    doc["cmd_t"] = cmdTopic;
  }

  if (kmType == KM_DEBUG || kmType == KM_WIFI || kmType == KM_ETH || kmType == KM_SYSINFO) {
    doc["ent_cat"] = "diagnostic";
  }

  if (kmType == KM_STATUS && unit != NULL) {
    doc["state_class"] = "measurement";
  }

  // Cumulative counters must be total_increasing rather than measurement: with
  // "measurement" Home Assistant's long-term statistics keep mean/min/max and
  // never a sum, so no consumption figure (litres per month, burner hours per
  // day) can be derived - which is the entire purpose of these three.
  if (strcmp(name, KM_STAT_TOPIC::BOILER_CONSUMPTION[config.mqtt.lang]) == 0 ||
      strcmp(name, KM_STAT_TOPIC::BOILER_LIFETIME_4[config.mqtt.lang]) == 0 || strcmp(name, "oilcounter") == 0) {
    doc["state_class"] = "total_increasing";
  }

  if (devType == TYP_SLIDER) {
    doc["mode"] = "slider";
    doc["min"] = devCfg.min;
    doc["max"] = devCfg.max;
    doc["step"] = devCfg.step;
  }
  if (devType == TYP_NUM) {
    doc["mode"] = "box";
    doc["min"] = devCfg.min;
    doc["max"] = devCfg.max;
    doc["step"] = devCfg.step;
  }

  if (devType == TYP_OPT) {
    JsonArray opts = doc["options"].to<JsonArray>();

    switch (devCfg.optType) {
    case OPT_OP_MODE:
      for (int i = 0; i < 3; i++) {
        opts.add(KM_CFG_ARRAY::OPMODE[config.mqtt.lang][i]);
      }
      break;
    case OPT_RED_MODE:
      for (int i = 0; i < 4; i++) {
        opts.add(KM_CFG_ARRAY::REDUCT_MODE[config.mqtt.lang][i]);
      }
      break;
    case OPT_HC_PRG:
      for (int i = 0; i < 9; i++) {
        opts.add(KM_CFG_ARRAY::HC_PROGRAM[config.mqtt.lang][i]);
      }
      break;
    case OPT_WW_CRC:
      for (int i = 0; i < 8; i++) {
        opts.add(KM_CFG_ARRAY::CIRC_INTERVAL[config.mqtt.lang][i]);
      }
      break;
    case OPT_HC1_SYSTEM:
    case OPT_HC2_SYSTEM:
      opts.add(KM_CFG_ARRAY::HEATING_SYSTEM[config.mqtt.lang][0]);
      opts.add(KM_CFG_ARRAY::HEATING_SYSTEM[config.mqtt.lang][1]);
      if (devCfg.optType == OPT_HC2_SYSTEM) {
        opts.add(KM_CFG_ARRAY::HEATING_SYSTEM[config.mqtt.lang][3]);
      }
      break;
    case OPT_ON_OFF:
      for (int i = 0; i < 2; i++) {
        opts.add(KM_CFG_ARRAY::ON_OFF[config.mqtt.lang][i]);
      }
      break;
    case OPT_SUMMER:
      for (int i = 0; i < 23; i++) {
        opts.add(KM_CFG_ARRAY::SUMMER[config.mqtt.lang][i]);
      }
      break;
    default:
      break;
    }
  }

  char willTopic[256];
  snprintf(willTopic, sizeof(willTopic), "%s/status", statePrefix);
  doc["avty_t"] = willTopic;

  // device
  JsonObject deviceObj = doc["dev"].to<JsonObject>();
  deviceObj["name"] = deviceName;
  deviceObj["ids"] = deviceId;
  deviceObj["mf"] = "Buderus";
  deviceObj["mdl"] = "KM271";
  deviceObj["sw"] = swVersion;

  char jsonString[1024];
  serializeJson(doc, jsonString);

  if (resetMqttConfig) {
    mqttPublish(configTopic, "", true);
  } else {
    mqttPublish(configTopic, jsonString, false);
  }
}

/**
 * *******************************************************************
 * @brief   force mqttDiscovery Setup function
 * @param   none
 * @return  none
 * *******************************************************************/
void mqttDiscoverySendConfig() { sendMqttConfig = true; }

/**
 * *******************************************************************
 * @brief   force mqttDiscovery Reset
 * @param   none
 * @return  none
 * *******************************************************************/
void mqttDiscoveryResetConfig() { resetMqttConfig = true; }

/**
 * *******************************************************************
 * @brief   mqttDiscovery Setup function
 * @param   none
 * @return  none
 * *******************************************************************/
void mqttSendHaCfg_KmCfg() {

  // copy config values
  snprintf(discoveryPrefix, sizeof(discoveryPrefix), "%s", config.mqtt.ha_topic);
  snprintf(statePrefix, sizeof(statePrefix), "%s", config.mqtt.topic);
  snprintf(deviceName, sizeof(deviceName), "%s", config.mqtt.ha_device);
  snprintf(deviceId, sizeof(deviceId), "%s", config.mqtt.ha_device);
  snprintf(swVersion, sizeof(swVersion), "%s", VERSION);
  if (!discoveryPrefix[0] || !statePrefix[0]) return;

  // These eight fields used to be sensors. Remove their old discovery topics
  // before announcing controls; retained deletion also clears broker leftovers.
  struct MigratedConfig { const char *name; const char *component; bool enabled; };
  const MigratedConfig migrated[] = {
    {KM_CFG_TOPIC::HC1_MAX_TEMP[config.mqtt.lang], "number", config.km271.use_hc1},
    {KM_CFG_TOPIC::HC1_TEMP_OFFSET[config.mqtt.lang], "number", config.km271.use_hc1},
    {KM_CFG_TOPIC::HC1_HEATING_SYSTEM[config.mqtt.lang], "select", config.km271.use_hc1},
    {KM_CFG_TOPIC::HC2_MAX_TEMP[config.mqtt.lang], "number", config.km271.use_hc2},
    {KM_CFG_TOPIC::HC2_TEMP_OFFSET[config.mqtt.lang], "number", config.km271.use_hc2},
    {KM_CFG_TOPIC::HC2_HEATING_SYSTEM[config.mqtt.lang], "select", config.km271.use_hc2},
    {KM_CFG_TOPIC::WW_PROCESSING[config.mqtt.lang], "select", config.km271.use_ww},
    {KM_CFG_TOPIC::WW_PRIO[config.mqtt.lang], "select", config.km271.use_ww},
  };
  for (const auto &entry : migrated) {
    char topic[256];
    snprintf(topic, sizeof(topic), "%s/sensor/%s/%s/config", discoveryPrefix, deviceId, entry.name);
    mqttPublish(topic, "", true);
    if (!entry.enabled) {
      snprintf(topic, sizeof(topic), "%s/%s/%s/%s/config", discoveryPrefix, entry.component, deviceId, entry.name);
      mqttPublish(topic, "", true);
    }
  }
  hc2MaxTemperatureLimit = km271GetConfigValueAdr()->hc2_heating_system == 3 ? 60 : 90;

  mqttHaConfig(KM_CMD_BTN, "restart", "restart", "button", NULL, NULL, "mdi:restart", TYP_BTN, textPar());

  // ----------------------------------------------------------------
  // Config values
  // ----------------------------------------------------------------

  // heating circuit 1 configuration
  if (config.km271.use_hc1) {

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_OPMODE[config.mqtt.lang], NULL, "select", NULL, NULL, "mdi:cog", TYP_OPT, optPar(OPT_OP_MODE));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_REDUCTION_MODE[config.mqtt.lang], NULL, "select", NULL, NULL, "mdi:cog", TYP_OPT, optPar(OPT_RED_MODE));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_PROGRAM[config.mqtt.lang], NULL, "select", NULL, NULL, "mdi:cog", TYP_OPT, optPar(OPT_HC_PRG));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_FROST_THRESHOLD[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT),
                 "mdi:thermometer", TYP_SLIDER, sliderPar("-20", "10", "1"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_SUMMER_THRESHOLD[config.mqtt.lang], NULL, "select", NULL, NULL, "mdi:thermometer", TYP_OPT,
                 optPar(OPT_SUMMER));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_NIGHT_TEMP[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT), "mdi:thermometer",
                 TYP_SLIDER, sliderPar("10", "30", "0.5"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_DAY_TEMP[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT), "mdi:thermometer",
                 TYP_SLIDER, sliderPar("10", "30", "0.5"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_HOLIDAY_TEMP[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT), "mdi:thermometer",
                 TYP_SLIDER, sliderPar("10", "30", "0.5"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_SWITCH_OFF_THRESHOLD[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT),
                 "mdi:thermometer", TYP_SLIDER, sliderPar("-20", "10", "1"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_SWITCH_ON_TEMP[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT),
                 "mdi:thermometer", TYP_SLIDER, sliderPar("0", "10", "1"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_INTERPR[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT), "mdi:thermometer",
                 TYP_SLIDER, sliderPar("30", "90", "1"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_HOLIDAY_DAYS[config.mqtt.lang], NULL, "number", "days", valueTmpl(VAL_SPLIT), "mdi:calendar", TYP_NUM,
                 numPar("0", "99", "1"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_MAX_TEMP[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT), "mdi:thermometer",
                 TYP_SLIDER, sliderPar("20", "90", "1"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_TEMP_OFFSET[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT), "mdi:thermometer",
                 TYP_SLIDER, sliderPar("-5", "5", "0.5"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_HEATING_SYSTEM[config.mqtt.lang], NULL, "select", NULL, NULL, "mdi:heating-coil", TYP_OPT, optPar(OPT_HC1_SYSTEM));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_REMOTECTRL[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:remote", TYP_TEXT, textPar());

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_TIMER01[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_TIMER02[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_TIMER03[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_TIMER04[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_TIMER05[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_TIMER06[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_TIMER07[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_TIMER08[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_TIMER09[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_TIMER10[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_TIMER11[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_TIMER12[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_TIMER13[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC1_TIMER14[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
  }

  // heating circuit 2 configuration
  if (config.km271.use_hc2) {
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_OPMODE[config.mqtt.lang], NULL, "select", NULL, NULL, "mdi:cog", TYP_OPT, optPar(OPT_OP_MODE));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_REDUCTION_MODE[config.mqtt.lang], NULL, "select", NULL, NULL, "mdi:cog", TYP_OPT, optPar(OPT_RED_MODE));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_PROGRAM[config.mqtt.lang], NULL, "select", NULL, NULL, "mdi:cog", TYP_OPT, optPar(OPT_HC_PRG));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_FROST_THRESHOLD[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT),
                 "mdi:thermometer", TYP_SLIDER, sliderPar("-20", "10", "1"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_SUMMER_THRESHOLD[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT),
                 "mdi:thermometer", TYP_SLIDER, sliderPar("9", "31", "1"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_NIGHT_TEMP[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT), "mdi:thermometer",
                 TYP_SLIDER, sliderPar("10", "30", "0.5"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_DAY_TEMP[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT), "mdi:thermometer",
                 TYP_SLIDER, sliderPar("10", "30", "0.5"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_HOLIDAY_TEMP[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT), "mdi:thermometer",
                 TYP_SLIDER, sliderPar("10", "30", "0.5"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_SWITCH_OFF_THRESHOLD[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT),
                 "mdi:thermometer", TYP_SLIDER, sliderPar("-20", "10", "1"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_SWITCH_ON_TEMP[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT),
                 "mdi:thermometer", TYP_SLIDER, sliderPar("0", "10", "1"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_INTERPR[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT), "mdi:thermometer",
                 TYP_SLIDER, sliderPar("30", "90", "1"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_HOLIDAY_DAYS[config.mqtt.lang], NULL, "number", "days", valueTmpl(VAL_SPLIT), "mdi:calendar", TYP_NUM,
                 numPar("0", "99", "1"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_MAX_TEMP[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT), "mdi:thermometer",
                 TYP_SLIDER, sliderPar("20", hc2MaxTemperatureLimit == 60 ? "60" : "90", "1"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_TEMP_OFFSET[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT), "mdi:thermometer",
                 TYP_SLIDER, sliderPar("-5", "5", "0.5"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_HEATING_SYSTEM[config.mqtt.lang], NULL, "select", NULL, NULL, "mdi:heating-coil", TYP_OPT, optPar(OPT_HC2_SYSTEM));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_REMOTECTRL[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:remote", TYP_TEXT, textPar());

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_TIMER01[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_TIMER02[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_TIMER03[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_TIMER04[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_TIMER05[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_TIMER06[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_TIMER07[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_TIMER08[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_TIMER09[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_TIMER10[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_TIMER11[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_TIMER12[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_TIMER13[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::HC2_TIMER14[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:timer-outline", TYP_TEXT, textPar());
  }

  // hot-water config values
  if (config.km271.use_ww) {
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::WW_OPMODE[config.mqtt.lang], NULL, "select", NULL, NULL, "mdi:cog", TYP_OPT, optPar(OPT_OP_MODE));
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::WW_PRIO[config.mqtt.lang], NULL, "select", NULL, NULL, "mdi:thermometer-chevron-up", TYP_OPT, optPar(OPT_ON_OFF));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::WW_TEMP[config.mqtt.lang], "temperature", "number", "°C", valueTmpl(VAL_SPLIT), "mdi:thermometer",
                 TYP_SLIDER, sliderPar("30", "60", "1"));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::WW_PROCESSING[config.mqtt.lang], NULL, "select", NULL, NULL, "mdi:water-thermometer-outline", TYP_OPT,
                 optPar(OPT_ON_OFF));

    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::WW_CIRCULATION[config.mqtt.lang], NULL, "select", NULL, NULL, "mdi:water-sync", TYP_OPT,
                 optPar(OPT_WW_CRC));
  }

  // general config values
  mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::LANGUAGE[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:translate", TYP_TEXT, textPar());
  mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::SCREEN[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:monitor", TYP_TEXT, textPar());
  mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::BURNER_TYP[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:gas-burner", TYP_TEXT, textPar());
  mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::BUILDING_TYP[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:home", TYP_TEXT, textPar());

  mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::MAX_BOILER_TEMP[config.mqtt.lang], "temperature", "sensor", "°C", valueTmpl(VAL_SPLIT),
               "mdi:thermometer-alert", TYP_TEXT, textPar());

  mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::PUMP_LOGIC[config.mqtt.lang], "temperature", "sensor", "°C", valueTmpl(VAL_SPLIT), "mdi:thermometer",
               TYP_TEXT, textPar());

  mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::EXHAUST_THRESHOLD[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_SPLIT), "mdi:thermometer-alert",
               TYP_TEXT, textPar());

  mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::BURNER_MIN_MOD[config.mqtt.lang], NULL, "sensor", "%", valueTmpl(VAL_SPLIT), "mdi:percent", TYP_TEXT,
               textPar());

  mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::BURNER_MOD_TIME[config.mqtt.lang], NULL, "sensor", "s", valueTmpl(VAL_SPLIT), "mdi:clock-outline", TYP_TEXT,
               textPar());

  mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::TIME_OFFSET[config.mqtt.lang], NULL, "sensor", "s/d", valueTmpl(VAL_SPLIT), "mdi:clock-outline", TYP_TEXT,
               textPar());

  if (config.km271.use_solar) {
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::SOLAR_OPMODE[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:cog", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::SOLAR_ENABLE[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:cog", TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::SOLAR_TEMP_MAX[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_SPLIT), "mdi:thermometer-alert",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_CONFIG, KM_CFG_TOPIC::SOLAR_TEMP_MIN[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_SPLIT), "mdi:thermometer-alert",
                 TYP_TEXT, textPar());
  }
}
void mqttSendHaCfg_KmStat() {
  // ----------------------------------------------------------------
  // Status values
  // ----------------------------------------------------------------

  // STATUS VALUES HC1
  if (config.km271.use_hc1) {
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_FLOW_SETPOINT[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
                 textPar());

    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_FLOW_TEMP[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
                 textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_HEAT_CURVE1[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
                 textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_HEAT_CURVE2[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
                 textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_HEAT_CURVE3[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
                 textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_MIXER[config.mqtt.lang], NULL, "sensor", "%", NULL, "mdi:thermometer", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_OFF_TIME_OPT[config.mqtt.lang], NULL, "sensor", "min", NULL, "mdi:clock-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_ON_TIME_OPT[config.mqtt.lang], NULL, "sensor", "min", NULL, "mdi:clock-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_OV1_AUTOMATIC[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF),
                 "mdi:information-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_OV1_FROST[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_OV1_HOLIDAY[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF),
                 "mdi:information-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_OV1_MANUAL[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_OV1_OFFTIME_OPT[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF),
                 "mdi:information-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_OV1_ONTIME_OPT[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF),
                 "mdi:information-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_OV1_SCREED_DRY[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF),
                 "mdi:information-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_OV1_WW_PRIO[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_OV2_DAY[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_OV2_EXT_SENS_ERR[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
                 "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_OV2_FLOW_AT_MAX[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
                 "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_OV2_FLOW_SENS_ERR[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
                 "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_OV2_NO_COM_REMOTE[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
                 "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_OV2_REMOTE_ERR[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
                 "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_OV2_SUMMER[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_PUMP[config.mqtt.lang], NULL, "sensor", "%", NULL, "mdi:heat-pump-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_ROOM_SETPOINT[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
                 textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC1_ROOM_TEMP[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
                 textPar());
  }
  // STATUS VALUES HC2
  if (config.km271.use_hc2) {
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_FLOW_SETPOINT[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
                 textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_FLOW_TEMP[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
                 textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_HEAT_CURVE1[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
                 textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_HEAT_CURVE2[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
                 textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_HEAT_CURVE3[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
                 textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_MIXER[config.mqtt.lang], NULL, "sensor", "%", NULL, "mdi:thermometer", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_OFF_TIME_OPT[config.mqtt.lang], NULL, "sensor", "min", NULL, "mdi:clock-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_ON_TIME_OPT[config.mqtt.lang], NULL, "sensor", "min", NULL, "mdi:clock-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_OV1_AUTOMATIC[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF),
                 "mdi:information-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_OV1_FROST[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_OV1_HOLIDAY[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_OV1_MANUAL[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_OV1_OFFTIME_OPT[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF),
                 "mdi:information-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_OV1_ONTIME_OPT[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF),
                 "mdi:information-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_OV1_SCREED_DRY[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF),
                 "mdi:information-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_OV1_WW_PRIO[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_OV2_DAY[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_OV2_EXT_SENS_ERR[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
                 "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_OV2_FLOW_AT_MAX[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
                 "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_OV2_FLOW_SENS_ERR[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
                 "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_OV2_NO_COM_REMOTE[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
                 "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_OV2_REMOTE_ERR[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
                 "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_OV2_SUMMER[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_PUMP[config.mqtt.lang], NULL, "sensor", "%", NULL, "mdi:heat-pump-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_ROOM_SETPOINT[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
                 textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::HC2_ROOM_TEMP[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
                 textPar());
  }

  // STATUS VALUES WW
  if (config.km271.use_ww) {
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_ONTIME_OPT[config.mqtt.lang], NULL, "sensor", "min", NULL, "mdi:clock-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_PUMP_CHARGE[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:heat-pump-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_PUMP_CIRC[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:heat-pump-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_PUMP_SOLAR[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:heat-pump-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_SETPOINT[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
                 textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_TEMP[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_OV1_AUTO[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_OV1_DESINFECT[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_OV1_HOLIDAY[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_OV1_RELOAD[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_OV1_WW_STAY_COLD[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
                 "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_OV1_ERR_ANODE[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
                 "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_OV1_ERR_DESINFECT[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
                 "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_OV1_ERR_SENSOR[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
                 "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_OV2_DAY[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_OV2_HOT[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_OV2_LOAD[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_OV2_MANUAL[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_OV2_OFF_TIME_OPT[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF),
                 "mdi:information-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_OV2_ON_TIME_OPT[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF),
                 "mdi:information-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_OV2_PRIO[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::WW_OV2_RELOAD[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
  }

  // STATUS VALUES BOILER/BURNER
  if (config.oilmeter.use_virtual_meter) {
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_CONSUMPTION[config.mqtt.lang], "volume", "sensor", "L", NULL, "mdi:barrel-outline", TYP_TEXT,
                 textPar());
  }
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_CONTROL[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:gas-burner", TYP_TEXT, textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_ERR_AUX_SENS[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
               "mdi:alert-circle-outline", TYP_TEXT, textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_ERR_BURNER[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK), "mdi:alert-circle-outline",
               TYP_TEXT, textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_ERR_EXHAUST[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
               "mdi:alert-circle-outline", TYP_TEXT, textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_ERR_EXT[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK), "mdi:alert-circle-outline",
               TYP_TEXT, textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_ERR_GAS_SENS[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
               "mdi:alert-circle-outline", TYP_TEXT, textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_ERR_SAFETY[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK), "mdi:alert-circle-outline",
               TYP_TEXT, textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_ERR_SENSOR[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK), "mdi:alert-circle-outline",
               TYP_TEXT, textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_ERR_STAY_COLD[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ERR_OK),
               "mdi:alert-circle-outline", TYP_TEXT, textPar());

  // live alarm bits decoded from telegram 0xaa42 (ERR_Alarmstatus). These are
  // published on every change but had no discovery entry at all, so nothing in
  // Home Assistant could see - let alone automate on - an active burner fault.
  // Exposed as binary_sensor/problem so they can drive notifications directly.
  // The four undocumented bits (02/08/20/80) stay unregistered on purpose:
  // their meaning is unknown, and labelling an unknown bit "problem" would
  // produce alarms nobody can act on.
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::ALARM_BURNER[config.mqtt.lang], "problem", "binary_sensor", NULL, NULL, "mdi:alert-circle-outline", TYP_TEXT,
               textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::ALARM_EXHAUST[config.mqtt.lang], "problem", "binary_sensor", NULL, NULL, "mdi:alert-circle-outline", TYP_TEXT,
               textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::ALARM_BOILER_FLOW[config.mqtt.lang], "problem", "binary_sensor", NULL, NULL, "mdi:alert-circle-outline",
               TYP_TEXT, textPar());
  if (config.km271.use_hc2) {
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::ALARM_HC2_FLOW_SENS[config.mqtt.lang], "problem", "binary_sensor", NULL, NULL, "mdi:alert-circle-outline",
                 TYP_TEXT, textPar());
  }

  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_LIFETIME_4[config.mqtt.lang], "duration", "sensor", "min", NULL, "mdi:clock-outline", TYP_TEXT,
               textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_ON_TEMP[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
               textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_OFF_TEMP[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
               textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_SETPOINT[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
               textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_TEMP[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT, textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_STATE_ACTIVE[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:gas-burner",
               TYP_TEXT, textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_STATE_GASTEST[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:gas-burner",
               TYP_TEXT, textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_STATE_PER_FREE[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:gas-burner",
               TYP_TEXT, textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_STATE_PER_HIGH[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:gas-burner",
               TYP_TEXT, textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_STATE_PROTECT[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:gas-burner",
               TYP_TEXT, textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_STATE_STAGE1[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:gas-burner",
               TYP_TEXT, textPar());
  // was a copy-paste duplicate of STAGE1, so STAGE2 was published but never
  // had an entity
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::BOILER_STATE_STAGE2[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:gas-burner",
               TYP_TEXT, textPar());

  // general status values
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::OUTSIDE_TEMP[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT, textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::OUTSIDE_TEMP_DAMPED[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
               textPar());
  mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::EXHAUST_TEMP[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT, textPar());

  // solar FM244
  if (config.km271.use_solar) {
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::SOLAR_LOAD[config.mqtt.lang], NULL, "sensor", NULL, valueTmpl(VAL_ON_OFF), "mdi:information-outline",
                 TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::SOLAR_WW[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT, textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::SOLAR_COLLECTOR[config.mqtt.lang], "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT,
                 textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::SOLAR_RUNTIME[config.mqtt.lang], "duration", "sensor", "min", NULL, "mdi:clock-outline", TYP_TEXT,
                 textPar());
    mqttHaConfig(KM_STATUS, KM_STAT_TOPIC::SOLAR_9147[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:information-outline", TYP_TEXT, textPar());
  }
}

void mqttSendHaCfg_KmMisc() {

  // optional Sensors
  if (config.sensor.ch1_enable) {
    char topic1[32];
    EspStrUtil::EspStrUtil::replace_whitespace(config.sensor.ch1_name, topic1, sizeof(topic1));
    mqttHaConfig(KM_SENS, topic1, "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT, textPar());
  }
  if (config.sensor.ch2_enable) {
    char topic2[32];
    EspStrUtil::EspStrUtil::replace_whitespace(config.sensor.ch2_name, topic2, sizeof(topic2));
    mqttHaConfig(KM_SENS, topic2, "temperature", "sensor", "°C", NULL, "mdi:thermometer", TYP_TEXT, textPar());
  }

  // Oilcounter
  if (config.oilmeter.use_hardware_meter) {
    // published in hundredths of a litre (see sendOilmeter()), so it needs the
    // /100 template - without it Home Assistant showed a bare unitless integer
    // reading 100x the actual volume
    mqttHaConfig(KM_OIL, "oilcounter", "volume", "sensor", "L", "{{ value | float / 100 }}", "mdi:barrel-outline", TYP_TEXT, textPar());
  }

  // The GPIO input is independent of Logamatic message reception.
  mqttHaConfig(KM_INPUT, "external_input", "problem", "binary_sensor", NULL, NULL, "mdi:alert-circle-outline", TYP_TEXT, textPar());

  // Alarm
  if (config.km271.use_alarmMsg) {
    mqttHaConfig(KM_ALARM, KM_ERR_TOPIC::ERR_BUFF_1[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_ALARM, KM_ERR_TOPIC::ERR_BUFF_2[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_ALARM, KM_ERR_TOPIC::ERR_BUFF_3[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:alert-circle-outline", TYP_TEXT, textPar());
    mqttHaConfig(KM_ALARM, KM_ERR_TOPIC::ERR_BUFF_4[config.mqtt.lang], NULL, "sensor", NULL, NULL, "mdi:alert-circle-outline", TYP_TEXT, textPar());
  }
}

void mqttSendHaCfg_Sys() {

  // DEBUG INFO
  mqttHaConfig(KM_WIFI, "wifi_signal", NULL, "sensor", "%", "{{ value_json.signal }}", "mdi:signal", TYP_TEXT, textPar());
  mqttHaConfig(KM_WIFI, "wifi_rssi", NULL, "sensor", "dbm", "{{ value_json.rssi }}", "mdi:signal", TYP_TEXT, textPar());
  mqttHaConfig(KM_WIFI, "wifi_ip", NULL, "sensor", NULL, "{{ value_json.ip }}", "mdi:ip-outline", TYP_TEXT, textPar());

  mqttHaConfig(KM_ETH, "eth_ip", NULL, "sensor", NULL, "{{ value_json.ip }}", "mdi:ip-network", TYP_TEXT, textPar());
  mqttHaConfig(KM_ETH, "eth_status", NULL, "sensor", NULL, "{{ value_json.status }}", "mdi:lan", TYP_TEXT, textPar());
  mqttHaConfig(KM_ETH, "eth_link_speed", NULL, "sensor", "Mbps", "{{ value_json.link_speed }}", "mdi:lan", TYP_TEXT, textPar());
  mqttHaConfig(KM_ETH, "eth_full_duplex", NULL, "sensor", NULL, "{{ value_json.full_duplex }}", "mdi:lan", TYP_TEXT, textPar());

  mqttHaConfig(KM_DEBUG, "logmode", NULL, "sensor", NULL, "{{ value_json.logmode }}", "mdi:connection", TYP_TEXT, textPar());
  // how long the serial link to the Logamatic has been silent - the companion
  // to logmode, so a dead link is visible as a growing number rather than only
  // as a boolean that used to never change
  mqttHaConfig(KM_DEBUG, "rx_age_s", "duration", "sensor", "s", "{{ value_json.rx_age_s }}", "mdi:timer-outline", TYP_TEXT, textPar());
  mqttHaConfig(KM_DEBUG, "sw_version", NULL, "sensor", NULL, "{{ value_json.sw_version }}", "mdi:github", TYP_TEXT, textPar());

  mqttHaConfig(KM_SYSINFO, "restart_reason", NULL, "sensor", NULL,
               "{{ value_json.restart_reason if value_json is defined and value_json.restart_reason is string "
               "else (this.state if this.state not in ['unknown', 'unavailable'] else none) }}",
               "mdi:information-outline", TYP_TEXT, textPar());
  // Home Assistant ignores empty template output for numeric MQTT sensors.
  mqttHaConfig(KM_SYSINFO, "heap", NULL, "sensor", "%",
               "{{ value_json.heap.split(' ')[0] if value_json is defined and value_json.heap is string else '' }}",
               "mdi:memory", TYP_TEXT, textPar());
  mqttHaConfig(KM_SYSINFO, "flash", NULL, "sensor", "%",
               "{{ value_json.flash.split(' ')[0] if value_json is defined and value_json.flash is string else '' }}",
               "mdi:harddisk", TYP_TEXT, textPar());
}

/**
 * *******************************************************************
 * @brief   mqttDiscovery Cyclic function
 * @param   none
 * @return  none
 * *******************************************************************/
void mqttDiscoveryCyclic() {
  // Reuse the normal discovery cycle after a received/acknowledged system change.
  // Wait for an ongoing pass to finish so a change cannot be lost mid-pass.
  if (!sendMqttConfig && !resetMqttConfig && config.km271.use_hc2 &&
      hc2MaxTemperatureLimit != (km271GetConfigValueAdr()->hc2_heating_system == 3 ? 60 : 90)) {
    sendMqttConfig = true;
  }

  if (sendTimer.cycleTrigger(500) && (sendMqttConfig || resetMqttConfig)) {

    switch (mqttSendCnt) {
    case 0:
      mqttSendHaCfg_KmCfg();
      break;
    case 1:
      mqttSendHaCfg_KmStat();
      break;
    case 2:
      mqttSendHaCfg_KmMisc();
      break;
    case 3:
      mqttSendHaCfg_Sys();
      sendMqttConfig = false;
      resetMqttConfig = false;
      break;

    default:
      mqttSendCnt = -1;
      break;
    }
    mqttSendCnt = (mqttSendCnt + 1) % 4;
  }
}
