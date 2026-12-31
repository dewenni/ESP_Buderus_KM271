#include "esp_log.h"
#include <HTTPClient.h>
#include <basics.h>
#include <WiFiMgn.h>
#include <km271.h>
#include <message.h>
#include <telnet.h>
#include <ctype.h>

/* D E C L A R A T I O N S ****************************************************/
#define MSG_BUF_SIZE 1024 // buffer size for messaging

#define HEAP_CHECK_INTERVAL 10000 // check every x seconds
#define HEAP_LOW_PERCENTAGE 10    // min value for free heap in Percentage
#define HEAP_SAMPLE_COUNT 3       // sample count for heap leak

// Heap check variables
static uint32_t totalHeap = 0;
static uint32_t heapSamples[HEAP_SAMPLE_COUNT];
static int sampleIndex = 0;
static char pushoverBuffer[MSG_BUF_SIZE]; // Buffer for Pushover messages
static const char *TAG = "MSG";           // LOG TAG
esp_log_level_t logLevel = ESP_LOG_INFO;
static s_logdata kmLog, sysLog;
static portMUX_TYPE logMux = portMUX_INITIALIZER_UNLOCKED;
// IDF may deliver prefix, body and newline in separate calls. Keep concurrent
// tasks separate without allocations; excess unfinished lines are flushed.
struct PendingLogLine {
  TaskHandle_t task = nullptr;
  char text[MAX_LOG_ENTRY] = {};
  size_t length = 0;
  bool escape = false;
};
static PendingLogLine pendingLogLines[4];
static bool logRecording = true;
static unsigned nextPendingLogLine = 0;
// Reserve the high cursor bit for the log source, so changing sources resets readers.
static constexpr uint32_t LOG_REVISION_MASK = 0x7fffffffU;
static HTTPClient http;

static muTimer pushoverSendTimer = muTimer();
static muTimer checkHeapTimer = muTimer();
static muTimer mainTimer = muTimer();           // timer for cyclic info
static muTimer cyclicSendStatTimer = muTimer(); // timer to send periodic km271 messages
static muTimer cyclicSendCfgTimer = muTimer();  // timer to send periodic km271 messages



/**
 * *******************************************************************
 * @brief   get LogBuffer
 * @param   typ
 * @return  s_logdata
 * *******************************************************************/
s_logdata *getLogBuffer(e_logTyp typ) {
  switch (typ) {
  case SYSLOG:
    return &sysLog;
    break;
  case KMLOG:
    return &kmLog;
    break;
  default:
    return NULL;
    break;
  }
}

/**
 * *******************************************************************
 * @brief   Function to initialize heap monitoring
 * @param   none
 * @return  none
 * *******************************************************************/
void initHeapMonitoring() {
  totalHeap = esp_get_free_heap_size(); // Get total available heap memory

  // Initialize the ring buffer with the current heap values
  for (int i = 0; i < HEAP_SAMPLE_COUNT; i++) {
    heapSamples[i] = totalHeap;
  }
}

/**
 * *******************************************************************
 * @brief   Function to calculate the moving average of the heap
 * @param   none
 * @return  none
 * *******************************************************************/
size_t getAverageHeap() {
  size_t sum = 0;
  for (int i = 0; i < HEAP_SAMPLE_COUNT; i++) {
    sum += heapSamples[i];
  }
  return sum / HEAP_SAMPLE_COUNT;
}

/**
 * *******************************************************************
 * @brief   Function to monitor the heap status
 * @param   none
 * @return  none
 * *******************************************************************/
void checkHeapStatus() {
  static int filledSamples = 0; // Tracks how many samples have been collected

  // Check if totalHeap has been initialized properly to avoid division by zero
  if (totalHeap == 0) {
    ESP_LOGW(TAG, "Error: totalHeap is 0, make sure initHeapMonitoring() was called.");
    return;
  }

  // Get the current free heap
  uint32_t currentHeap = esp_get_free_heap_size();

  // Add the current value to the ring buffer
  heapSamples[sampleIndex] = currentHeap;
  sampleIndex = (sampleIndex + 1) % HEAP_SAMPLE_COUNT;

  // Track the number of samples until the buffer is fully filled at least once
  if (filledSamples < HEAP_SAMPLE_COUNT) {
    filledSamples++;
    return; // Do not perform checks until we have enough samples
  }

  // Calculate the average of the last values
  size_t averageHeap = getAverageHeap();

  // Check if the free heap is below 10% of the total heap
  if ((averageHeap * 100 / totalHeap) < HEAP_LOW_PERCENTAGE) {
    ESP_LOGW(TAG, "Warning: Heap memory below %i %%!", HEAP_LOW_PERCENTAGE);
    if (config.pushover.enable) {
      addPushoverMsg("Warning: free Heap memory is critical!");
    }
  }
}

/**
 * *******************************************************************
 * @brief   set Log Level for ESP_LOG messages
 * @param   level
 * @return  none
 * *******************************************************************/
void setLogLevel(uint8_t level) {

  if (level == 1) {
    logLevel = ESP_LOG_ERROR;
    ESP_LOGI(TAG, "LogLevel: ESP_LOG_ERROR");
  } else if (level == 2) {
    logLevel = ESP_LOG_WARN;
    ESP_LOGI(TAG, "LogLevel: ESP_LOG_WARN");
  } else if (level == 3) {
    logLevel = ESP_LOG_INFO;
    ESP_LOGI(TAG, "LogLevel: ESP_LOG_INFO");
  } else {
    logLevel = ESP_LOG_DEBUG;
    ESP_LOGI(TAG, "LogLevel: ESP_LOG_DEBUG");
  }
  esp_log_level_set("*", logLevel);
  esp_log_level_set("ARDUINO", ESP_LOG_WARN);
}

/**
 * *******************************************************************
 * @brief   custom callback function for ESP_LOG messages
 * @param   format, args
 * @return  vprintf(format, args)
 * *******************************************************************/
// Called with logMux held. Only remove the numeric IDF timestamp immediately
// after the severity, never parentheses in the tag or message body.
static void storeLogLine(s_logdata &data, const char *message, const char *timestamp) {
  if (&data == &sysLog) {
    while (isspace(static_cast<unsigned char>(*message))) ++message;
  }
  if (!*message) return;
  char cleaned[MAX_LOG_ENTRY];
  const char *suffix = nullptr;
  if (&data == &sysLog && strchr("EWIDV", message[0]) && message[1] == ' ' && message[2] == '(') {
    const char *end = message + 3;
    while (isdigit(static_cast<unsigned char>(*end))) ++end;
    if (end > message + 3 && *end == ')' && end[1] == ' ') suffix = end + 1;
  }
  if (suffix) {
    snprintf(cleaned, sizeof(cleaned), "%c %s", message[0], suffix);
    message = cleaned;
  }
  char entry[MAX_LOG_ENTRY] = {};
  const int prefixLength = snprintf(entry, sizeof(entry), "[%s]  ", timestamp);
  if (prefixLength < 0) return;
  size_t length = static_cast<size_t>(prefixLength);
  if (length >= sizeof(entry)) length = sizeof(entry) - 1;
  // Truncate the message deliberately at the existing entry limit.
  while (*message && length < sizeof(entry) - 1) entry[length++] = *message++;
  entry[length] = '\0';
  memcpy(data.buffer[data.lastLine], entry, sizeof(entry));
  data.lastLine = (data.lastLine + 1) % MAX_LOG_LINES;
  if (data.count < MAX_LOG_LINES) ++data.count;
  data.revision = (data.revision + 1) & LOG_REVISION_MASK;
}

static void captureLogFragment(const char *fragment, TaskHandle_t task, const char *timestamp) {
  portENTER_CRITICAL(&logMux);
  if (!logRecording) {
    portEXIT_CRITICAL(&logMux);
    return;
  }
  PendingLogLine *line = nullptr;
  for (auto &pending : pendingLogLines) {
    if (pending.task == task) { line = &pending; break; }
  }
  if (!line) {
    for (auto &pending : pendingLogLines) {
      if (!pending.task) { line = &pending; break; }
    }
  }
  if (!line) {
    line = &pendingLogLines[nextPendingLogLine++ % 4];
    storeLogLine(sysLog, line->text, timestamp);
    *line = PendingLogLine{};
  }
  line->task = task;
  for (const char *p = fragment; *p; ++p) {
    if (*p == '\n') {
      storeLogLine(sysLog, line->text, timestamp);
      line->length = 0;
      line->text[0] = '\0';
      line->escape = false;
    } else if (*p == '\033') {
      line->escape = true;
    } else if (line->escape) {
      if (*p == 'm') line->escape = false;
    } else if (*p != '\r' && line->length < sizeof(line->text) - 1) {
      line->text[line->length++] = *p;
      line->text[line->length] = '\0';
    }
    // Discard overflow until newline rather than creating spurious log rows.
  }
  if (line->length == 0 && !line->escape) line->task = nullptr;
  portEXIT_CRITICAL(&logMux);
}

int custom_vprintf(const char *format, va_list args) {
  // create a copy of va_list
  va_list args_copy;
  va_copy(args_copy, args);

  char raw_message[MAX_LOG_ENTRY];

  // copy message to raw_message
  const int length = vsnprintf(raw_message, sizeof(raw_message), format, args_copy);

  if (length >= 0) {
    const TaskHandle_t task = xTaskGetCurrentTaskHandle();
    const char *timestamp = EspStrUtil::getDateTimeString();
    captureLogFragment(raw_message, task, timestamp);
    // The terminating newline may have been truncated as well.
    if (length >= static_cast<int>(sizeof(raw_message))) captureLogFragment("\n", task, timestamp);
  }

  // forward to telnet stream
  if (telnetIF.serialStream) {
    telnet.printf("%s", raw_message);
    if (strchr(raw_message, '\n')) telnetShell();
  }

  // release copy of va_list
  va_end(args_copy);

  return vprintf(format, args);
}


/**
 * *******************************************************************
 * @brief   clear Logbuffer
 * @param   none
 * @return  none
 * *******************************************************************/
void clearLogBuffer(e_logTyp typ) {
  s_logdata *data = getLogBuffer(typ);
  if (!data) return;
  portENTER_CRITICAL(&logMux);
  if (typ == SYSLOG) {
    for (auto &pending : pendingLogLines) pending = PendingLogLine{};
  }
  data->lastLine = 0;
  data->count = 0;
  data->revision = (data->revision + 1) & LOG_REVISION_MASK;
  for (int i = 0; i < MAX_LOG_LINES; i++) {
    memset(data->buffer[i], 0, sizeof(data->buffer[i]));
  }
  portEXIT_CRITICAL(&logMux);
}

void setLogRecording(bool enabled) {
  portENTER_CRITICAL(&logMux);
  logRecording = enabled;
  if (!enabled) {
    for (auto &pending : pendingLogLines) pending = PendingLogLine{};
  }
  portEXIT_CRITICAL(&logMux);
}

uint32_t logRevision(e_logTyp typ) {
  s_logdata *data = getLogBuffer(typ);
  if (!data) return 0;
  portENTER_CRITICAL(&logMux);
  const uint32_t revision = data->revision | (static_cast<uint32_t>(typ) << 31);
  portEXIT_CRITICAL(&logMux);
  return revision;
}

void readLogBatch(e_logTyp typ, bool full, uint32_t cursor, LogBatch &batch) {
  s_logdata *data = getLogBuffer(typ);
  const uint32_t source = static_cast<uint32_t>(typ) << 31;
  portENTER_CRITICAL(&logMux);
  uint32_t remaining = (data->revision - (cursor & LOG_REVISION_MASK)) & LOG_REVISION_MASK;
  batch.reset = full || (cursor & ~LOG_REVISION_MASK) != source || remaining > data->count;
  if (batch.reset) remaining = data->count;
  batch.count = remaining < LOG_BATCH_LINES ? remaining : LOG_BATCH_LINES;
  int index = (data->lastLine + MAX_LOG_LINES - remaining) % MAX_LOG_LINES;
  for (uint8_t i = 0; i < batch.count; ++i) {
    memcpy(batch.entries[i], data->buffer[index], MAX_LOG_ENTRY);
    index = (index + 1) % MAX_LOG_LINES;
  }
  batch.cursor = source | ((data->revision - remaining + batch.count) & LOG_REVISION_MASK);
  batch.more = remaining > batch.count;
  portEXIT_CRITICAL(&logMux);
}

/**
 * *******************************************************************
 * @brief   add new entry to LogBuffer
 * *******************************************************************/
void addLogBuffer(e_logTyp typ, const char *message) {
  s_logdata *data = getLogBuffer(typ);
  if (!data || !*message) return;
  const char *timestamp = EspStrUtil::getDateTimeString();
  portENTER_CRITICAL(&logMux);
  storeLogLine(*data, message, timestamp);
  portEXIT_CRITICAL(&logMux);
}

/**
 * *******************************************************************
 * @brief   Setup for Telegram bot
 * @param   none
 * @return  none
 * *******************************************************************/
void messageSetup() {
  memset(pushoverBuffer, 0, sizeof(pushoverBuffer));

  setLogLevel(ESP_LOG_INFO);            // inital log level - will be changed after config setup
  esp_log_set_vprintf(&custom_vprintf); // set custom vprintf callback function

  // Enable serial port
  Serial.begin(115200);

  initHeapMonitoring();
}

/**
 * *******************************************************************
 * @brief   Message from KM271
 * @param   typ, desc, value
 * @return  none
 * *******************************************************************/
void km271Msg(e_kmMsgTyp typ, const char *desc, const char *value) {
  char newCfgTopic[256];
  char tmpMsg[256];

  switch (typ) {
  case KM_TYP_CONFIG: { // config values from Logamatic

    // desc = subtopic / value = value
    if (config.mqtt.enable) {
      snprintf(newCfgTopic, sizeof(newCfgTopic), "%s/config/%s", config.mqtt.topic, desc);
      mqttPublish(newCfgTopic, value, config.mqtt.config_retain);
    }
    if ((config.log.enable || telnetIF.km271Stream) && config.log.filter == LOG_FILTER_VALUES) {
      snprintf(tmpMsg, sizeof(tmpMsg), "Config: %s = %s", desc, value);
      // Keep three timer points inside MAX_LOG_ENTRY, including the timestamp.
      // Only presentation is compacted; MQTT above keeps its topic and value.
      if (strlen(desc) == 11 &&
          (!strncmp(desc, "HK1_Timer", 9) || !strncmp(desc, "HK2_Timer", 9) ||
           !strncmp(desc, "hc1_timer", 9) || !strncmp(desc, "hc2_timer", 9)) &&
          desc[9] >= '0' && desc[9] <= '1' && desc[10] >= '0' && desc[10] <= '9' &&
          (desc[9] != '0' || desc[10] != '0') && (desc[9] != '1' || desc[10] <= '4')) {
        size_t used = snprintf(tmpMsg, sizeof(tmpMsg), "Config: %.3s_T%.2s=", desc, desc + 9);
        for (const char *p = value; *p && used + 1 < sizeof(tmpMsg); ++p)
          if (*p != ' ') tmpMsg[used++] = *p;
        tmpMsg[used] = '\0';
      }
      if (config.log.enable) addLogBuffer(KMLOG, tmpMsg);
      if (telnetIF.km271Stream) telnet.println(tmpMsg);
    }
    break;
  }

  case KM_TYP_STATUS: // status values from Logamatic

    // desc = subtopic / value = value
    if (config.mqtt.enable) {
      snprintf(newCfgTopic, sizeof(newCfgTopic), "%s/status/%s", config.mqtt.topic, desc);
      mqttPublish(newCfgTopic, value, false);
    }
    if (config.log.enable && config.log.filter == LOG_FILTER_VALUES) {
      snprintf(tmpMsg, sizeof(tmpMsg), "Status: %s = %s", desc, value);
      addLogBuffer(KMLOG, tmpMsg);
    }
    if (telnetIF.km271Stream && config.log.filter == LOG_FILTER_VALUES) {
      snprintf(tmpMsg, sizeof(tmpMsg), "Status: %s = %s", desc, value);
      telnet.println(tmpMsg);
    }
    break;

  case KM_TYP_SENSOR: // sensor values from optional OneWire sensor

    // desc = subtopic / value = value
    if (config.mqtt.enable) {
      snprintf(newCfgTopic, sizeof(newCfgTopic), "%s/sensor/%s", config.mqtt.topic, desc);
      mqttPublish(newCfgTopic, value, false);
    }
    if (config.log.enable && config.log.filter == LOG_FILTER_VALUES) {
      snprintf(tmpMsg, sizeof(tmpMsg), "Sensor: %s = %s", desc, value);
      addLogBuffer(KMLOG, tmpMsg);
    }
    if (telnetIF.km271Stream && config.log.filter == LOG_FILTER_VALUES) {
      snprintf(tmpMsg, sizeof(tmpMsg), "Sensor: %s = %s", desc, value);
      telnet.println(tmpMsg);
    }
    break;

  case KM_TYP_ALARM: // unacknowledged alarm message from Logamatic

    // desc = subtopic / value = value
    if (config.mqtt.enable) {
      snprintf(newCfgTopic, sizeof(newCfgTopic), "%s/alarm/%s", config.mqtt.topic, desc);
      mqttPublish(newCfgTopic, value, false);
    }
    if (config.pushover.enable && (config.pushover.filter == MSG_FILTER_ALARM || config.pushover.filter == MSG_FILTER_INFO)) {
      snprintf(tmpMsg, sizeof(tmpMsg), "%s = %s", desc, value);
      addPushoverMsg(tmpMsg);
    }
    if (config.log.enable && (config.log.filter == LOG_FILTER_ALARM || config.log.filter == LOG_FILTER_INFO)) {
      snprintf(tmpMsg, sizeof(tmpMsg), "%s = %s", desc, value);
      addLogBuffer(KMLOG, tmpMsg);
    }
    if (telnetIF.km271Stream && (config.log.filter == LOG_FILTER_ALARM || config.log.filter == LOG_FILTER_INFO)) {
      snprintf(tmpMsg, sizeof(tmpMsg), "%s = %s", desc, value);
      telnet.println(tmpMsg);
    }
    break;

  case KM_TYP_ALARM_H: // acknowledged alarm message from Logamatic (History)

    // desc = subtopic / value = value
    if (config.mqtt.enable) {
      snprintf(newCfgTopic, sizeof(newCfgTopic), "%s/alarm/%s", config.mqtt.topic, desc);
      mqttPublish(newCfgTopic, value, false);
    }
    break;

  case KM_TYP_DEBUG: // all messages from Logamatic - filtered by config.debug.filter

    // desc = description / value = NONE
    if (config.mqtt.enable) {
      snprintf(newCfgTopic, sizeof(newCfgTopic), "%s/debug_message", config.mqtt.topic);
      mqttPublish(newCfgTopic, desc, false);
    }
    if (config.log.enable && config.log.filter == LOG_FILTER_DEBUG) {
      snprintf(tmpMsg, sizeof(tmpMsg), "debug : %s", desc);
      addLogBuffer(KMLOG, tmpMsg);
    }
    if (telnetIF.km271Stream && config.log.filter == LOG_FILTER_DEBUG) {
      snprintf(tmpMsg, sizeof(tmpMsg), "debug : %s", desc);
      telnet.println(tmpMsg);
    }
    break;

  case KM_TYP_MESSAGE: // feedback messages from Logamatic

    // desc = description / value = NONE
    if (config.mqtt.enable) {
      snprintf(newCfgTopic, sizeof(newCfgTopic), "%s/message", config.mqtt.topic);
      mqttPublish(newCfgTopic, desc, false);
    }
    if (config.pushover.enable && config.pushover.filter == MSG_FILTER_INFO) {
      snprintf(tmpMsg, sizeof(tmpMsg), "Message: %s", desc);
      addPushoverMsg(tmpMsg);
    }
    if (config.log.enable && config.log.filter == LOG_FILTER_INFO) {
      snprintf(tmpMsg, sizeof(tmpMsg), "Message : %s", desc);
      addLogBuffer(KMLOG, tmpMsg);
    }
    if (telnetIF.km271Stream && config.log.filter == LOG_FILTER_INFO) {
      snprintf(tmpMsg, sizeof(tmpMsg), "Message : %s", desc);
      telnet.println(tmpMsg);
    }
    break;

  case KM_TYP_INFO: // additional info message from Logamatic (only mqtt)

    // desc = description / value = NONE
    if (config.mqtt.enable) {
      snprintf(newCfgTopic, sizeof(newCfgTopic), "%s/info", config.mqtt.topic);
      mqttPublish(newCfgTopic, desc, false);
    }
    break;

  case KM_TYP_KM_DEBUG: // additional debug message from Logamatic (only mqtt)

    // desc = description / value = NONE
    if (config.mqtt.enable) {
      snprintf(newCfgTopic, sizeof(newCfgTopic), "%s/debug", config.mqtt.topic);
      mqttPublish(newCfgTopic, desc, false);
    }
    break;

  case KM_TYP_UNDEF_MSG: // unknown messages from Logamatic

    // desc = description / value = NONE
    if (config.mqtt.enable) {
      snprintf(newCfgTopic, sizeof(newCfgTopic), "%s/undefined_message", config.mqtt.topic);
      mqttPublish(newCfgTopic, desc, false);
    }
    if (config.log.enable && config.log.filter == LOG_FILTER_UNKNOWN) {
      snprintf(tmpMsg, sizeof(tmpMsg), "undef msg : %s", desc);
      addLogBuffer(KMLOG, tmpMsg);
    }
    if (telnetIF.km271Stream && config.log.filter == LOG_FILTER_UNKNOWN) {
      snprintf(tmpMsg, sizeof(tmpMsg), "undef msg : %s", desc);
      telnet.println(tmpMsg);
    }
    break;

  default:
    break;
  }
}

/**
 * *******************************************************************
 * @brief   add a message to Pushover Send-Buffer
 * @param   str
 * @return  none
 * *******************************************************************/
void addPushoverMsg(const char *str) {
  const char *bufferFullMsg = "send buffer full!";
  int remainingSpace = MSG_BUF_SIZE - strlen(pushoverBuffer) - 1;
  if (remainingSpace >= (strlen(str) + 1)) {
    snprintf(pushoverBuffer + strlen(pushoverBuffer), remainingSpace + 1, "%s\n", str);
  } else if (remainingSpace >= (strlen(bufferFullMsg) + 1)) {
    snprintf(pushoverBuffer + strlen(pushoverBuffer), remainingSpace + 1, "%s\n", bufferFullMsg);
  } else {
    ESP_LOGE(TAG, "Pushover send buffer full!");
  }
}

/**
 * *******************************************************************
 * @brief   send Pushover Message
 * @param   str
 * @return  none
 * *******************************************************************/
void sendPushoverMsg() {
  JsonDocument notification;
  notification["token"] = config.pushover.token;   // required
  notification["user"] = config.pushover.user_key; // required
  notification["message"] = pushoverBuffer;        // required
  notification["title"] = config.wifi.hostname;    // optional

  // Create a buffer to serialize the JSON object
  char jsonBuffer[256 + MSG_BUF_SIZE];
  serializeJson(notification, jsonBuffer, sizeof(jsonBuffer));

  http.begin("http://api.pushover.net/1/messages.json"); // using http instead of https, because https needs >40kb of Heap memory!!!
  http.addHeader("Content-Type", "application/json");
  http.setReuse(false);
  http.POST(jsonBuffer);                             // Send the POST request with the JSON data
  http.end();                                        // Close the connection
  memset(pushoverBuffer, 0, sizeof(pushoverBuffer)); // clean message buffer
}

/**
 * *******************************************************************
 * @brief   check Debug Filter format
 * @param   input       given input string
 * @param   input_len   input string length
 * @param   msg         return string
 * @param   msg_len     return string length
 * @return  true:
 * *******************************************************************/
bool setDebugFilter(char *input, size_t input_len, char *errMsg, size_t errMsg_len) {
  if (input_len == 32) { // 32 characters: 11 Hex-values + 10 separators "_"
    // Iteration thru payload
    char payloadCpy[33];
    snprintf(payloadCpy, sizeof(payloadCpy), "%s", input);
    char *token = strtok(input, "_");
    size_t i = 0;
    while (token != NULL && i < 11) {
      // check, if the substring contains valid hex values
      size_t tokenLen = strlen(token);
      if (tokenLen != 2 || (!isxdigit(token[0]) && token[0] != 'X') || (!isxdigit(token[1]) && token[1] != 'X')) {
        // invalid hex values found
        strncpy(errMsg, "invalid hex parameter", errMsg_len);
        return false;
      }
      token = strtok(NULL, "_"); // next substring
      i++;
    }
    // check if all 11 hex values are found
    if (i == 11) {
      // everything seems to be valid - save
      snprintf(config.debug.filter, sizeof(config.debug.filter), "%s", payloadCpy);
      configSaveToFile();
      return true;
    } else {
      // not enough hex values found
      strncpy(errMsg, "not enough hex parameter", errMsg_len);
      return false;
    }
  } else {
    // invalid parameter length
    strncpy(errMsg, "invalid parameter size", errMsg_len);
    return false;
  }
}

/**
 * *******************************************************************
 * @brief   Message Cyclic Loop
 * @param   none
 * @return  none
 * *******************************************************************/
void messageCyclic() {
  // send Pushover message if something inside the buffer
  if (pushoverSendTimer.cycleTrigger(2000) && config.pushover.enable && (wifi.connected || eth.connected)) {
    if (strlen(pushoverBuffer)) {
      ESP_LOGI(TAG, "Pushover Message sent");
      sendPushoverMsg();
    }
  }

  // check HEAP
  if (checkHeapTimer.cycleTrigger(10000)) {
    checkHeapStatus();
  }

  // Send all km271 values from time to time. Skipped while the serial link is
  // down: the whole point of this resend is freshness, and replaying the
  // cached struct with a new timestamp when nothing is actually being received
  // is what made a dead link look like a healthy boiler in Home Assistant.
  if (!setupMode && config.mqtt.cyclicSendMin > 0 && mqttIsConnected() && km271GetLogMode()) {
    if (cyclicSendCfgTimer.delayOnTrigger(true, config.mqtt.cyclicSendMin * 60000)) {
      sendAllKmCfgValues();
    }
    if (cyclicSendStatTimer.delayOnTrigger(true, (config.mqtt.cyclicSendMin * 60000) + 2000)) {
      sendAllKmStatValues();
      cyclicSendCfgTimer.delayReset();
      cyclicSendStatTimer.delayReset();
    }
  }

  // send cyclic infos
  if (mainTimer.cycleTrigger(10000) && !setupMode && mqttIsConnected()) {
    sendWiFiInfo();
    sendETHInfo();
    sendKM271Info();
    sendKM271Debug();
    sendSysInfo();
  }
}
