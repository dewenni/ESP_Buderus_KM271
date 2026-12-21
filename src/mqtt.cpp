#include <atomic>
#include <basics.h>
#include <WiFiMgn.h>
#include <gpioOutput.h>
#include <km271.h>
#include <language.h>
#include <message.h>
#include <mqtt.h>
#include <mqttDiscovery.h>
#include <oilmeter.h>
#include <queue>
#include <simulation.h>

#define PAYLOAD_LEN 512
#define MAX_MQTT_CMD 20

struct s_MqttMessage {
  char topic[512];
  char payload[PAYLOAD_LEN];
  int len;
};

/* D E C L A R A T I O N S ****************************************************/
static void processMqttMessage();
static AsyncMqttClient mqtt_client;
static bool bootUpMsgDone, setupDone = false;
static int targetIndex = -1;
static const char *TAG = "MQTT"; // LOG TAG
static char lastError[64] = "---";
static int mqtt_retry = 0;
static muTimer mqttReconnectTimer;
static std::atomic<bool> mqttTransportDisconnected{true};
static bool mqttReconnectRequested = false;
static bool mqttDisconnectStarted = false;
static s_cfg_mqtt mqttConnectionConfig;
static char mqttClientId[sizeof(config.wifi.hostname)];
static char mqttWillTopic[256];
static char haStatusTopic[128];
static bool km271sendRequest = false;
static int km271sendCnt = 0;
static muTimer km271sendTimer;
std::queue<s_MqttMessage> mqttCmdQueue;

// addMqttCmd() is called from onMqttMessage(), which AsyncMqttClient invokes
// directly on the AsyncTCP task - mqttCyclic()/processMqttMessage() drain the
// same queue from the loop task. std::queue (backed by std::deque) gives no
// thread-safety of its own, so every push/pop/size/empty/front access below
// is wrapped in this short critical section.
static portMUX_TYPE mqttQueueMux = portMUX_INITIALIZER_UNLOCKED;

/**
 * *******************************************************************
 * @brief   add message to mqtt command buffer
 * @param   topic, payload, len
 * @return  none
 * *******************************************************************/
void addMqttCmd(const char *topic, const char *payload, int len) {
  portENTER_CRITICAL(&mqttQueueMux);
  bool queueFull = (mqttCmdQueue.size() >= MAX_MQTT_CMD);
  if (!queueFull) {
    s_MqttMessage message;
    strncpy(message.topic, topic, sizeof(message.topic) - 1);
    message.topic[sizeof(message.topic) - 1] = '\0';

    strncpy(message.payload, payload, sizeof(message.payload) - 1);
    message.payload[sizeof(message.payload) - 1] = '\0';

    message.len = len;

    mqttCmdQueue.push(message);
  }
  portEXIT_CRITICAL(&mqttQueueMux);

  if (!queueFull) {
    ESP_LOGD(TAG, "add msg to buffer: %s, %s", topic, payload);
  } else {
    ESP_LOGE(TAG, "too many commands within too short time");
  }
}

/**
 * *******************************************************************
 * @brief   mqtt publish wrapper
 * @param   topic, payload, retained
 * @return  none
 * *******************************************************************/
void mqttPublish(const char *topic, const char *payload, boolean retained) { mqtt_client.publish(topic, 0, retained, payload); }

/**
 * *******************************************************************
 * @brief   helper function to add subject to mqtt topic
 * @param   none
 * @return  none
 * *******************************************************************/
const char *addTopic(const char *suffix) {
  static char newTopic[256];
  snprintf(newTopic, sizeof(newTopic), "%s%s", config.mqtt.topic, suffix);
  return newTopic;
}

/**
 * *******************************************************************
 * @brief   helper function to add subject to mqtt topic
 * @param   none
 * @return  none
 * *******************************************************************/
const char *addCfgCmdTopic(const char *suffix) {
  static char newTopic[256];
  snprintf(newTopic, sizeof(newTopic), "%s/setvalue/%s", config.mqtt.topic, suffix);
  return newTopic;
}

/**
 * *******************************************************************
 * @brief   MQTT callback function for incoming message
 * @param   topic, payload
 * @return  none
 * *******************************************************************/
void onMqttMessage(char *topic, char *payload, AsyncMqttClientMessageProperties properties, size_t len, size_t index, size_t total) {

  s_MqttMessage msgCpy;

  msgCpy.len = len;

  if (topic == NULL) {
    msgCpy.topic[0] = '\0';
  } else {
    strncpy(msgCpy.topic, topic, sizeof(msgCpy.topic) - 1);
    msgCpy.topic[sizeof(msgCpy.topic) - 1] = '\0';
  }
  if (payload != NULL && len > 0 && len < PAYLOAD_LEN) {
    memcpy(msgCpy.payload, payload, len);
    msgCpy.payload[len] = '\0';
  } else {
    // Also covers len >= PAYLOAD_LEN, which previously fell through every
    // branch and left msgCpy.payload as uninitialised stack. That garbage was
    // then queued, atoi()'d and could be written to the boiler as a setpoint
    // whenever it happened to parse inside a valid range.
    msgCpy.payload[0] = '\0';
    msgCpy.len = 0;
  }

  addMqttCmd(msgCpy.topic, msgCpy.payload, msgCpy.len);

  ESP_LOGI(TAG, "msg received | topic: %s | payload: %s", msgCpy.topic, msgCpy.payload);
}

/**
 * *******************************************************************
 * @brief   callback function if MQTT gets connected
 * @param   none
 * @return  none
 * *******************************************************************/
void onMqttConnect(bool sessionPresent) {
  mqtt_retry = 0;
  ESP_LOGI(TAG, "MQTT connected");
  // Once connected, publish an announcement...
  sendWiFiInfo();
  // ... and resubscribe
  mqtt_client.subscribe(addTopic("/cmd/#"), 0);
  mqtt_client.subscribe(addTopic("/setvalue/#"), 0);

  // GPIO output commands use explicit setvalue topics. Subscribe to both
  // language variants so changing the MQTT language does not break control.
  for (int lang = 0; lang < MAX_LANG; lang++) {
    mqtt_client.subscribe(addCfgCmdTopic(gpioOutputCommandTopic(GPIO_OUT_32, lang)), 0);
    mqtt_client.subscribe(addCfgCmdTopic(gpioOutputCommandTopic(GPIO_OUT_33, lang)), 0);
  }

  // Report the current output state after every (re)connect.
  publishAllGpioOutputStatus();

  if (config.mqtt.ha_enable) {
    mqtt_client.subscribe(haStatusTopic, 0);
  }
}

/**
 * *******************************************************************
 * @brief   callback function if MQTT gets disconnected
 * @param   none
 * @return  none
 * *******************************************************************/
void onMqttDisconnect(AsyncMqttClientDisconnectReason reason) {

  switch (reason) {
  case AsyncMqttClientDisconnectReason::TCP_DISCONNECTED:
    snprintf(lastError, sizeof(lastError), "TCP DISCONNECTED");
    break;
  case AsyncMqttClientDisconnectReason::MQTT_UNACCEPTABLE_PROTOCOL_VERSION:
    snprintf(lastError, sizeof(lastError), "MQTT UNACCEPTABLE PROTOCOL VERSION");
    break;
  case AsyncMqttClientDisconnectReason::MQTT_IDENTIFIER_REJECTED:
    snprintf(lastError, sizeof(lastError), "MQTT IDENTIFIER REJECTED");
    break;
  case AsyncMqttClientDisconnectReason::MQTT_SERVER_UNAVAILABLE:
    snprintf(lastError, sizeof(lastError), "MQTT SERVER UNAVAILABLE");
    break;
  case AsyncMqttClientDisconnectReason::MQTT_MALFORMED_CREDENTIALS:
    snprintf(lastError, sizeof(lastError), "MQTT MALFORMED CREDENTIALS");
    break;
  case AsyncMqttClientDisconnectReason::MQTT_NOT_AUTHORIZED:
    snprintf(lastError, sizeof(lastError), "MQTT NOT AUTHORIZED");
    break;
  case AsyncMqttClientDisconnectReason::TLS_BAD_FINGERPRINT:
    snprintf(lastError, sizeof(lastError), "TLS BAD FINGERPRINT");
    break;
  default:
    snprintf(lastError, sizeof(lastError), "UNKNOWN ERROR");
    break;
  }
  mqttTransportDisconnected.store(true);
}

/**
 * *******************************************************************
 * @brief   is MQTT connected
 * @param   none
 * @return  none
 * *******************************************************************/
bool mqttIsConnected() { return mqtt_client.connected(); }

const char *mqttGetLastError() { return lastError; }

void mqttReconnect() {
  if (config.mqtt.enable && !setupMode) {
    mqttReconnectRequested = true;
  }
}

bool mqttIsReconnecting() { return mqttReconnectRequested; }

bool mqttIsConnecting() {
  return mqttReconnectRequested || (!mqttTransportDisconnected.load() && !mqttIsConnected());
}

static void mqttApplySettings() {
  // AsyncMqttClient retains pointers: keep this connection's parameters alive
  // and unchanged while the settings form is being edited.
  mqttConnectionConfig = config.mqtt;
  snprintf(mqttClientId, sizeof(mqttClientId), "%s", config.wifi.hostname);
  snprintf(mqttWillTopic, sizeof(mqttWillTopic), "%s/status", mqttConnectionConfig.topic);
  snprintf(haStatusTopic, sizeof(haStatusTopic), "%s/status", mqttConnectionConfig.ha_topic);
  mqtt_client.setServer(mqttConnectionConfig.server, mqttConnectionConfig.port);
  mqtt_client.setClientId(mqttClientId);
  mqtt_client.setCredentials(mqttConnectionConfig.user[0] ? mqttConnectionConfig.user : nullptr,
                             mqttConnectionConfig.user[0] ? mqttConnectionConfig.password : nullptr);
  mqtt_client.setWill(mqttWillTopic, 0, true, "offline");
}

static void mqttConnect() {
  if (mqttTransportDisconnected.load()) {
    mqttApplySettings();
    mqttTransportDisconnected.store(false);
    mqtt_client.connect();
  }
}

/**
 * *******************************************************************
 * @brief   Basic MQTT setup
 * @param   none
 * @return  none
 * *******************************************************************/
void mqttSetup() {

  mqtt_client.onConnect(onMqttConnect);
  mqtt_client.onDisconnect(onMqttDisconnect);
  mqtt_client.onMessage(onMqttMessage);
  mqttApplySettings();
  mqtt_client.setKeepAlive(10);

  ESP_LOGI(TAG, "MQTT setup done!");
}

/**
 * *******************************************************************
 * @brief   MQTT cyclic function
 * @param   none
 * @return  none
 * *******************************************************************/
void mqttCyclic() {

  // process incoming messages
  portENTER_CRITICAL(&mqttQueueMux);
  bool haveCmd = !mqttCmdQueue.empty();
  portEXIT_CRITICAL(&mqttQueueMux);
  if (haveCmd) {
    processMqttMessage();
  }

  // call setup when connection is established
  if (config.mqtt.enable && !setupMode && !setupDone && (eth.connected || wifi.connected)) {
    mqttSetup();
    setupDone = true;
  }

  if (mqttReconnectRequested) {
    if (!mqttDisconnectStarted) {
      mqttDisconnectStarted = true;
      if (!mqttTransportDisconnected.load()) {
        mqtt_client.disconnect(true);
      }
    }
    // connected() becomes false before the TCP disconnect callback completes.
    // Wait for that callback before reconfiguring or starting another attempt.
    if (!mqttTransportDisconnected.load()) {
      return;
    }
    mqttReconnectRequested = false;
    mqttDisconnectStarted = false;
    mqtt_retry = 0;
    mqttReconnectTimer.delayReset();
    snprintf(lastError, sizeof(lastError), "---");
    ESP_LOGI(TAG, "MQTT connection test requested");
  }

  // Automatic reconnect to the mqtt broker if the connection is lost. This
  // never reboots the device: an unreachable broker (Home Assistant being
  // updated, the broker container restarting, a mistyped server address) says
  // nothing about this device's health, and restarting would drop the decoded
  // boiler state, both log ring buffers and the NTP sync without fixing
  // anything. The old behaviour rebooted after ~150 s and kept doing so for
  // the whole outage, which also made it very hard to push an OTA update to
  // correct the setting that caused it. Retries continue indefinitely with a
  // backoff capped at MQTT_RECONNECT * MQTT_RETRY_MAX.
  if (!mqtt_client.connected() && (wifi.connected || eth.connected)) {
    if (mqtt_retry == 0) {
      mqtt_retry++;
      mqttConnect();
      ESP_LOGI(TAG, "MQTT - connection attempt: %i", mqtt_retry);
    } else if (mqttReconnectTimer.delayOnTrigger(true, MQTT_RECONNECT * mqtt_retry)) {
      mqttReconnectTimer.delayReset();
      if (mqtt_retry < MQTT_RETRY_MAX) {
        mqtt_retry++; // capped, so the backoff stops growing and cannot overflow
      }
      mqttConnect();
      ESP_LOGI(TAG, "MQTT - connection attempt: %i", mqtt_retry);
    }
  }

  // send bootup messages after restart and established mqtt connection
  if (!bootUpMsgDone && mqtt_client.connected()) {
    bootUpMsgDone = true;
    char tempMessage[128];
    snprintf(tempMessage, sizeof(tempMessage), "%s\n(%s)", KM_INFO_MSG::RESTARTED[config.lang], EspSysUtil::RestartReason::get());
    km271Msg(KM_TYP_MESSAGE, tempMessage, "");

    // send initial mqtt discovery messages after restart
    if (config.mqtt.ha_enable) {
      mqttDiscoverySendConfig();
    }
  }

  // call mqttDiscovery cyclic function if HA is activated
  if (config.mqtt.ha_enable && mqtt_client.connected()) {
    mqttDiscoveryCyclic();
  }

  // on request send HA-Discovery config and all km271 config and status values
  if (km271sendTimer.cycleTrigger(3000) && km271sendRequest) {
    switch (km271sendCnt) {
    case 0:
      mqttDiscoverySendConfig(); // send discovery configuration
      break;
    case 1:
      sendAllKmCfgValues(); // send all config values
      break;
    case 2:
      sendAllKmStatValues(); // send all status values
      km271sendRequest = false;
      break;
    default:
      km271sendCnt = -1;
      break;
    }
    km271sendCnt = (km271sendCnt + 1) % 3;
  }
}

/**
 * *******************************************************************
 * @brief   MQTT callback function for incoming message
 * @param   topic, payload
 * @return  none
 * *******************************************************************/
void processMqttMessage() {

  portENTER_CRITICAL(&mqttQueueMux);
  s_MqttMessage msgCpy = mqttCmdQueue.front();
  portEXIT_CRITICAL(&mqttQueueMux);

  ESP_LOGD(TAG, "process msg from buffer: %s, %s", msgCpy.topic, msgCpy.payload);

  // payload as number
  // wide enough that the range checks inside km271sendCmd() see the value the
  // user actually sent: as int16_t, publishing 286 to a 30..60 setpoint wrapped
  // to 30 and was accepted as valid, and the oil counter (in 1/100 L) could only
  // express 0..327.67 L before wrapping negative
  long intVal = 0;
  float floatVal = 0.0;
  if (msgCpy.len > 0) {
    intVal = atol(msgCpy.payload);
    floatVal = atoff(msgCpy.payload);
  }

  // restart ESP command
  if (strcasecmp(msgCpy.topic, addTopic(MQTT_CMD::RESTART[config.mqtt.lang])) == 0) {
    km271Msg(KM_TYP_MESSAGE, "restart requested!", "");
    EspSysUtil::RestartReason::saveLocal("mqtt command");
    yield();
    delay(1000);
    yield();
    ESP.restart();
  }
  // send sim data
  else if (strcasecmp(msgCpy.topic, addTopic(MQTT_CMD::SIMDATA[config.mqtt.lang])) == 0) {
    if (config.sim.enable) {
      km271Msg(KM_TYP_MESSAGE, "start sending sim data", "");
      startSimData();
    } else {
      km271Msg(KM_TYP_MESSAGE, "simulation mode not active", "");
    }
  }
  // Service command
  else if (strcasecmp(msgCpy.topic, addTopic(MQTT_CMD::SERVICE[config.mqtt.lang])) == 0) {
    if (msgCpy.len == 23) { // 23 characters: 8 Hex-values + 7 separators "_"
      uint8_t hexArray[8];
      // Iteration thru payload
      char *token = strtok(msgCpy.payload, "_");
      size_t i = 0;
      bool validHex = true;
      while (token != NULL && i < 8) {
        // check, if the substring contains valid hex values
        size_t tokenLen = strlen(token);
        if (tokenLen != 2 || !isxdigit(token[0]) || !isxdigit(token[1])) {
          // Invalid hex - report and stop parsing, but fall through to the
          // queue pop at the end of this function. This used to "return",
          // which left the message at the head of the queue forever:
          // mqttCyclic() re-entered this function on every loop iteration,
          // republishing the error at loop rate and blocking every subsequent
          // MQTT command until the device was rebooted.
          km271Msg(KM_TYP_MESSAGE, "invalid hex parameter", "");
          validHex = false;
          break;
        }
        hexArray[i] = strtol(token, NULL, 16); // convert hex strings to uint8_t
        token = strtok(NULL, "_");             // next substring
        i++;
      }
      // check if all 8 hex values are found
      if (!validHex) {
        // already reported above
      } else if (i == 8) {
        // everything seems to be valid - call service function
        if (km271sendServiceCmd(hexArray)) {
          km271Msg(KM_TYP_MESSAGE, "service message accepted", "");
        } else {
          // first byte is the KM271 Data-Type and is also used as the
          // "command pending" sentinel for the send-queue - 0x00 can't be
          // queued, it would be silently dropped instead of transmitted.
          km271Msg(KM_TYP_MESSAGE, "service message rejected: first byte must not be 00", "");
        }
      } else {
        // not enough hex values found
        km271Msg(KM_TYP_MESSAGE, "not enough hex parameter", "");
      }
    } else {
      // invalid parameter length
      km271Msg(KM_TYP_MESSAGE, "invalid parameter size", "");
    }
  }
  // enable / disable debug
  else if (strcasecmp(msgCpy.topic, addTopic(MQTT_CMD::DEBUG[config.mqtt.lang])) == 0) {
    if (intVal == 1) {
      config.debug.enable = true;
      configSaveToFile();
      km271Msg(KM_TYP_MESSAGE, "debug enabled", "");
    } else if (intVal == 0) {
      config.debug.enable = false;
      configSaveToFile();
      km271Msg(KM_TYP_MESSAGE, "debug disabled", "");
    }
  }
  // set debug filter
  else if (strcasecmp(msgCpy.topic, addTopic(MQTT_CMD::SET_DEBUG_FLT[config.mqtt.lang])) == 0) {
    char errMsg[256];
    if (setDebugFilter(msgCpy.payload, strlen(msgCpy.payload), errMsg, sizeof(errMsg))) {
      km271Msg(KM_TYP_MESSAGE, "filter accepted", "");
    } else {
      km271Msg(KM_TYP_MESSAGE, errMsg, "");
    }
  }
  // get debug filter
  else if (strcasecmp(msgCpy.topic, addTopic(MQTT_CMD::GET_DEBUG_FLT[config.mqtt.lang])) == 0) {
    km271Msg(KM_TYP_MESSAGE, config.debug.filter, "");
  }
  // set date and time
  else if (strcasecmp(msgCpy.topic, addTopic(MQTT_CMD::DATETIME[config.mqtt.lang])) == 0) {
    km271SetDateTimeNTP();
  }
  // set oilmeter
  else if (strcasecmp(msgCpy.topic, addTopic(MQTT_CMD::OILCNT[config.mqtt.lang])) == 0) {
    cmdSetOilmeter(intVal);
  }
  // GPIO32 / GPIO33 outputs (setvalue topics)
  else if (isGpioOutputCommandTopic(msgCpy.topic, GPIO_OUT_32) || isGpioOutputCommandTopic(msgCpy.topic, GPIO_OUT_33)) {
    e_gpioOutput output = isGpioOutputCommandTopic(msgCpy.topic, GPIO_OUT_32) ? GPIO_OUT_32 : GPIO_OUT_33;
    bool gpioState = false;
    if (parseGpioOutputPayload(msgCpy.payload, msgCpy.len, gpioState)) {
      setGpioOutputState(output, gpioState);
    } else {
      km271Msg(KM_TYP_MESSAGE, output == GPIO_OUT_32 ? "invalid GPIO32 payload" : "invalid GPIO33 payload", "");
    }
  }
  // homeassistant/status
  else if (config.mqtt.ha_enable && strcmp(msgCpy.topic, haStatusTopic) == 0) {
    if (config.mqtt.ha_enable && strcmp(msgCpy.payload, "online") == 0) {
      km271Msg(KM_TYP_MESSAGE, "send discovery configuration", "");
      km271sendRequest = true;
    }
  }

  // HK1 Betriebsart
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC1_OPMODE[config.mqtt.lang])) == 0) {
    if (EspStrUtil::isNumber(msgCpy.payload)) {
      km271sendCmd(KM271_SENDCMD_HC1_OPMODE, intVal);
    } else if (msgCpy.len > 0) {
      targetIndex = -1;
      int arraySize = sizeof(KM_CFG_ARRAY::OPMODE[config.mqtt.lang]) / sizeof(KM_CFG_ARRAY::OPMODE[config.mqtt.lang][0]);
      for (int i = 0; i < arraySize; i++) {
        if (strcasecmp(KM_CFG_ARRAY::OPMODE[config.mqtt.lang][i], msgCpy.payload) == 0) {
          targetIndex = i;
          break;
        }
      }
      if (targetIndex != -1) {
        km271sendCmd(KM271_SENDCMD_HC1_OPMODE, targetIndex);
      }
    }
  }
  // HK2 Betriebsart
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC2_OPMODE[config.mqtt.lang])) == 0) {
    if (EspStrUtil::isNumber(msgCpy.payload)) {
      km271sendCmd(KM271_SENDCMD_HC2_OPMODE, intVal);
    } else if (msgCpy.len > 0) {
      targetIndex = -1;
      int arraySize = sizeof(KM_CFG_ARRAY::OPMODE[config.mqtt.lang]) / sizeof(KM_CFG_ARRAY::OPMODE[config.mqtt.lang][0]);
      for (int i = 0; i < arraySize; i++) {
        if (strcasecmp(KM_CFG_ARRAY::OPMODE[config.mqtt.lang][i], msgCpy.payload) == 0) {
          targetIndex = i;
          break;
        }
      }
      if (targetIndex != -1) {
        km271sendCmd(KM271_SENDCMD_HC2_OPMODE, targetIndex);
      }
    }
  }
  // HK1 Programm
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC1_PROGRAM[config.mqtt.lang])) == 0) {
    if (EspStrUtil::isNumber(msgCpy.payload)) {
      km271sendCmd(KM271_SENDCMD_HC1_PROGRAMM, intVal);
    } else if (msgCpy.len > 0) {
      targetIndex = -1;
      int arraySize = sizeof(KM_CFG_ARRAY::HC_PROGRAM[config.mqtt.lang]) / sizeof(KM_CFG_ARRAY::HC_PROGRAM[config.mqtt.lang][0]);
      for (int i = 0; i < arraySize; i++) {
        if (strcasecmp(KM_CFG_ARRAY::HC_PROGRAM[config.mqtt.lang][i], msgCpy.payload) == 0) {
          targetIndex = i;
          break;
        }
      }
      if (targetIndex != -1) {
        km271sendCmd(KM271_SENDCMD_HC1_PROGRAMM, targetIndex);
      }
    }
  }
  // HK2 Programm
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC2_PROGRAM[config.mqtt.lang])) == 0) {
    if (EspStrUtil::isNumber(msgCpy.payload)) {
      km271sendCmd(KM271_SENDCMD_HC2_PROGRAMM, intVal);
    } else if (msgCpy.len > 0) {
      targetIndex = -1;
      int arraySize = sizeof(KM_CFG_ARRAY::HC_PROGRAM[config.mqtt.lang]) / sizeof(KM_CFG_ARRAY::HC_PROGRAM[config.mqtt.lang][0]);
      for (int i = 0; i < arraySize; i++) {
        if (strcasecmp(KM_CFG_ARRAY::HC_PROGRAM[config.mqtt.lang][i], msgCpy.payload) == 0) {
          targetIndex = i;
          break;
        }
      }
      if (targetIndex != -1) {
        km271sendCmd(KM271_SENDCMD_HC2_PROGRAMM, targetIndex);
      }
    }
  }
  // HK1 Auslegung
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC1_INTERPR[config.mqtt.lang])) == 0) {
    km271sendCmd(KM271_SENDCMD_HC1_DESIGN_TEMP, intVal);
  }
  // HK2 Auslegung
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC2_INTERPR[config.mqtt.lang])) == 0) {
    km271sendCmd(KM271_SENDCMD_HC2_DESIGN_TEMP, intVal);
  }
  // HK1 Aussenhalt-Ab Temperatur
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC1_SWITCH_OFF_THRESHOLD[config.mqtt.lang])) == 0) {
    km271sendCmd(KM271_SENDCMD_HC1_SWITCH_OFF_THRESHOLD, intVal);
  }
  // HK2 Aussenhalt-Ab Temperatur
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC2_SWITCH_OFF_THRESHOLD[config.mqtt.lang])) == 0) {
    km271sendCmd(KM271_SENDCMD_HC2_SWITCH_OFF_THRESHOLD, intVal);
  }
  // HK1 Tag-Soll Temperatur
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC1_DAY_TEMP[config.mqtt.lang])) == 0) {
    km271sendCmdFlt(KM271_SENDCMD_HC1_DAY_SETPOINT, floatVal);
  }
  // HK2 Tag-Soll Temperatur
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC2_DAY_TEMP[config.mqtt.lang])) == 0) {
    km271sendCmdFlt(KM271_SENDCMD_HC2_DAY_SETPOINT, floatVal);
  }
  // HK1 Nacht-Soll Temperatur
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC1_NIGHT_TEMP[config.mqtt.lang])) == 0) {
    km271sendCmdFlt(KM271_SENDCMD_HC1_NIGHT_SETPOINT, floatVal);
  }
  // HK2 Nacht-Soll Temperatur
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC2_NIGHT_TEMP[config.mqtt.lang])) == 0) {
    km271sendCmdFlt(KM271_SENDCMD_HC2_NIGHT_SETPOINT, floatVal);
  }
  // HK1 Ferien-Soll Temperatur
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC1_HOLIDAY_TEMP[config.mqtt.lang])) == 0) {
    km271sendCmdFlt(KM271_SENDCMD_HC1_HOLIDAY_SETPOINT, floatVal);
  }
  // HK2 Ferien-Soll Temperatur
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC2_HOLIDAY_TEMP[config.mqtt.lang])) == 0) {
    km271sendCmdFlt(KM271_SENDCMD_HC2_HOLIDAY_SETPOINT, floatVal);
  }
  // WW Betriebsart
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::WW_OPMODE[config.mqtt.lang])) == 0) {
    if (EspStrUtil::isNumber(msgCpy.payload)) {
      km271sendCmd(KM271_SENDCMD_WW_OPMODE, intVal);
    } else if (msgCpy.len > 0) {
      targetIndex = -1;
      int arraySize = sizeof(KM_CFG_ARRAY::OPMODE[config.mqtt.lang]) / sizeof(KM_CFG_ARRAY::OPMODE[config.mqtt.lang][0]);
      for (int i = 0; i < arraySize; i++) {
        if (strcasecmp(KM_CFG_ARRAY::OPMODE[config.mqtt.lang][i], msgCpy.payload) == 0) {
          targetIndex = i;
          break;
        }
      }
      if (targetIndex != -1) {
        km271sendCmd(KM271_SENDCMD_WW_OPMODE, targetIndex);
      }
    }
  }
  // HK1 Sommer-Ab Temperatur
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC1_SUMMER_THRESHOLD[config.mqtt.lang])) == 0) {
    if (EspStrUtil::isNumber(msgCpy.payload)) {
      km271sendCmd(KM271_SENDCMD_HC1_SUMMER, intVal);
    } else if (msgCpy.len > 0) {
      targetIndex = -1;
      int arraySize = sizeof(KM_CFG_ARRAY::SUMMER[config.mqtt.lang]) / sizeof(KM_CFG_ARRAY::SUMMER[config.mqtt.lang][0]);
      for (int i = 0; i < arraySize; i++) {
        if (strcasecmp(KM_CFG_ARRAY::SUMMER[config.mqtt.lang][i], msgCpy.payload) == 0) {
          targetIndex = i + 9; // Values are 9..31 and array index is 0..22 - index 0 = value 9 / index 22 = value 31
          break;
        }
      }
      if (targetIndex != -1) {
        km271sendCmd(KM271_SENDCMD_HC1_SUMMER, targetIndex);
      }
    }
  }
  // HK1 Frost-Ab Temperatur
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC1_FROST_THRESHOLD[config.mqtt.lang])) == 0) {
    km271sendCmd(KM271_SENDCMD_HC1_FROST, intVal);
  }
  // HK2 Sommer-Ab Temperatur
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC2_SUMMER_THRESHOLD[config.mqtt.lang])) == 0) {
    if (EspStrUtil::isNumber(msgCpy.payload)) {
      km271sendCmd(KM271_SENDCMD_HC2_SUMMER, intVal);
    } else if (msgCpy.len > 0) {
      targetIndex = -1;
      int arraySize = sizeof(KM_CFG_ARRAY::SUMMER[config.mqtt.lang]) / sizeof(KM_CFG_ARRAY::SUMMER[config.mqtt.lang][0]);
      for (int i = 0; i < arraySize; i++) {
        if (strcasecmp(KM_CFG_ARRAY::SUMMER[config.mqtt.lang][i], msgCpy.payload) == 0) {
          targetIndex = i + 9; // Values are 9..31 and array index is 0..22 - index 0 = value 9 / index 22 = value 31
          break;
        }
      }
      if (targetIndex != -1) {
        km271sendCmd(KM271_SENDCMD_HC2_SUMMER, targetIndex);
      }
    }
  }
  // HK2 Frost-Ab Temperatur
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC2_FROST_THRESHOLD[config.mqtt.lang])) == 0) {
    km271sendCmd(KM271_SENDCMD_HC2_FROST, intVal);
  }
  // WW-Temperatur
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::WW_TEMP[config.mqtt.lang])) == 0) {
    km271sendCmd(KM271_SENDCMD_WW_SETPOINT, intVal);
  }
  // HK1 Ferien Tage
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC1_HOLIDAY_DAYS[config.mqtt.lang])) == 0) {
    km271sendCmd(KM271_SENDCMD_HC1_HOLIDAYS, intVal);
  }
  // HK2 Ferien Tage
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC2_HOLIDAY_DAYS[config.mqtt.lang])) == 0) {
    km271sendCmd(KM271_SENDCMD_HC2_HOLIDAYS, intVal);
  }
  // WW Pump Cycles
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::WW_CIRCULATION[config.mqtt.lang])) == 0) {
    if (EspStrUtil::isNumber(msgCpy.payload)) {
      km271sendCmd(KM271_SENDCMD_WW_PUMP_CYCLES, intVal);
    } else if (msgCpy.len > 0) {
      targetIndex = -1;
      int arraySize = sizeof(KM_CFG_ARRAY::CIRC_INTERVAL[config.mqtt.lang]) / sizeof(KM_CFG_ARRAY::CIRC_INTERVAL[config.mqtt.lang][0]);
      for (int i = 0; i < arraySize; i++) {
        if (strcasecmp(KM_CFG_ARRAY::CIRC_INTERVAL[config.mqtt.lang][i], msgCpy.payload) == 0) {
          targetIndex = i;
          break;
        }
      }
      if (targetIndex != -1) {
        km271sendCmd(KM271_SENDCMD_WW_PUMP_CYCLES, targetIndex);
      }
    }
  }
  // HK1 Reglereingriff
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC1_SWITCH_ON_TEMP[config.mqtt.lang])) == 0) {
    km271sendCmd(KM271_SENDCMD_HC1_SWITCH_ON_TEMP, intVal);
  }
  // HK2 Reglereingriff
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC2_SWITCH_ON_TEMP[config.mqtt.lang])) == 0) {
    km271sendCmd(KM271_SENDCMD_HC2_SWITCH_ON_TEMP, intVal);
  }
  // HK1 Absenkungsart
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC1_REDUCTION_MODE[config.mqtt.lang])) == 0) {
    if (EspStrUtil::isNumber(msgCpy.payload)) {
      km271sendCmd(KM271_SENDCMD_HC1_REDUCTION_MODE, intVal);
    } else {
      targetIndex = -1;
      int arraySize = sizeof(KM_CFG_ARRAY::REDUCT_MODE[config.mqtt.lang]) / sizeof(KM_CFG_ARRAY::REDUCT_MODE[config.mqtt.lang][0]);
      for (int i = 0; i < arraySize; i++) {
        if (strcasecmp(KM_CFG_ARRAY::REDUCT_MODE[config.mqtt.lang][i], msgCpy.payload) == 0) {
          targetIndex = i;
          break;
        }
      }
      km271sendCmd(KM271_SENDCMD_HC1_REDUCTION_MODE, targetIndex);
    }
  }
  // HK2 Absenkungsart
  else if (strcasecmp(msgCpy.topic, addCfgCmdTopic(KM_CFG_TOPIC::HC2_REDUCTION_MODE[config.mqtt.lang])) == 0) {
    if (EspStrUtil::isNumber(msgCpy.payload)) {
      km271sendCmd(KM271_SENDCMD_HC2_REDUCTION_MODE, intVal);
    } else {
      targetIndex = -1;
      int arraySize = sizeof(KM_CFG_ARRAY::REDUCT_MODE[config.mqtt.lang]) / sizeof(KM_CFG_ARRAY::REDUCT_MODE[config.mqtt.lang][0]);
      for (int i = 0; i < arraySize; i++) {
        if (strcasecmp(KM_CFG_ARRAY::REDUCT_MODE[config.mqtt.lang][i], msgCpy.payload) == 0) {
          targetIndex = i;
          break;
        }
      }
      km271sendCmd(KM271_SENDCMD_HC2_REDUCTION_MODE, targetIndex);
    }
  }

  portENTER_CRITICAL(&mqttQueueMux);
  mqttCmdQueue.pop(); // next entry in Queue
  portEXIT_CRITICAL(&mqttQueueMux);
}
