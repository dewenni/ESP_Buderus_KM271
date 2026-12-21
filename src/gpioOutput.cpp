#include <ctype.h>
#include <string.h>
#include <strings.h>

#include <Preferences.h>

#include <config.h>
#include <gpioOutput.h>
#include <language.h>
#include <message.h>

/* D E C L A R A T I O N S ****************************************************/
static const char *TAG = "GPIOOUT"; // LOG TAG

static const uint8_t gpioOutputPins[GPIO_OUT_COUNT] = {32, 33};
static bool gpioOutputStates[GPIO_OUT_COUNT] = {false, false};

static bool isValidOutput(e_gpioOutput output) { return output >= 0 && output < GPIO_OUT_COUNT; }

static const char *gpioOutputNvsKey(e_gpioOutput output) { return output == GPIO_OUT_32 ? "out32" : "out33"; }

// The outputs drive active-low relay modules: logical ON energizes the relay
// by pulling the pin LOW, logical OFF leaves the pin HIGH.
static int gpioOutputLevel(bool state) { return state ? LOW : HIGH; }

static bool loadGpioOutputState(e_gpioOutput output) {
  if (!isValidOutput(output)) {
    return false;
  }

  // Read-only open fails when the namespace has never been saved/committed yet.
  // That is normal on first boot; default to OFF.
  Preferences prefs;
  if (!prefs.begin("gpioout", true)) {
    ESP_LOGI(TAG, "no saved GPIO%u state in NVS yet - default OFF", gpioOutputPins[output]);
    return false;
  }
  bool state = prefs.getUChar(gpioOutputNvsKey(output), 0) != 0;
  prefs.end();
  return state;
}

static void saveGpioOutputState(e_gpioOutput output, bool state) {
  if (!isValidOutput(output)) {
    return;
  }

  // Open/write/end per change so the value is committed to NVS flash
  // immediately. Keeping a handle open without end() can leave the update
  // uncommitted and lose it on a power failure.
  Preferences prefs;
  if (!prefs.begin("gpioout", false)) {
    ESP_LOGE(TAG, "failed to open NVS for writing GPIO%u state", gpioOutputPins[output]);
    return;
  }
  size_t written = prefs.putUChar(gpioOutputNvsKey(output), state ? 1 : 0);
  prefs.end(); // commits
  if (written == 0) {
    ESP_LOGE(TAG, "failed to persist GPIO%u state", gpioOutputPins[output]);
  }
}

/**
 * *******************************************************************
 * @brief   setup the fixed GPIO outputs (IO32 and IO33)
 * @param   none
 * @return  none
 * *******************************************************************/
void setupGpioOutputs() {
  // Read the persisted state before configuring pins as outputs so the
  // intended level is known before the output driver is enabled.
  gpioOutputStates[GPIO_OUT_32] = loadGpioOutputState(GPIO_OUT_32);
  gpioOutputStates[GPIO_OUT_33] = loadGpioOutputState(GPIO_OUT_33);

  for (int output = 0; output < GPIO_OUT_COUNT; output++) {
    // Preload the output latch before enabling the pin, then enforce it after
    // pinMode(). On Arduino-ESP32 3.x pinMode(OUTPUT) can reset the level,
    // which left active-low relays in the wrong state at boot.
    uint8_t pin = gpioOutputPins[output];
    int level = gpioOutputLevel(gpioOutputStates[output]);
    digitalWrite(pin, level);
    pinMode(pin, OUTPUT);
    digitalWrite(pin, level);
  }
  ESP_LOGI(TAG, "GPIO outputs initialized (IO32=%s, IO33=%s)",
           gpioOutputStates[GPIO_OUT_32] ? "ON" : "OFF",
           gpioOutputStates[GPIO_OUT_33] ? "ON" : "OFF");
}

/**
 * *******************************************************************
 * @brief   get the current state of a GPIO output
 * @param   output
 * @return  true = ON, false = OFF
 * *******************************************************************/
bool getGpioOutputState(e_gpioOutput output) {
  if (!isValidOutput(output)) {
    return false;
  }
  return gpioOutputStates[output];
}

/**
 * *******************************************************************
 * @brief   set the state of a GPIO output, persist it and publish its MQTT status
 * @param   output, state
 * @return  none
 * *******************************************************************/
void setGpioOutputState(e_gpioOutput output, bool state) {
  if (!isValidOutput(output)) {
    return;
  }

  bool changed = (gpioOutputStates[output] != state);
  gpioOutputStates[output] = state;
  digitalWrite(gpioOutputPins[output], gpioOutputLevel(state));

  ESP_LOGI(TAG, "GPIO%u = %s", gpioOutputPins[output], state ? "ON" : "OFF");
  if (changed) {
    saveGpioOutputState(output, state);
    publishGpioOutputStatus(output);
  }
}

/**
 * *******************************************************************
 * @brief   parse an MQTT payload as an on/off command
 * @param   payload, len, state (result)
 * @return  true if the payload was valid
 * *******************************************************************/
bool parseGpioOutputPayload(const char *payload, size_t len, bool &state) {
  if (payload == nullptr || len == 0) {
    return false;
  }

  const char *start = payload;
  while (len > 0 && isspace(static_cast<unsigned char>(*start))) {
    start++;
    len--;
  }
  while (len > 0 && isspace(static_cast<unsigned char>(start[len - 1]))) {
    len--;
  }

  char value[16];
  if (len == 0 || len >= sizeof(value)) {
    return false;
  }
  memcpy(value, start, len);
  value[len] = '\0';

  if (strcasecmp(value, "1") == 0 || strcasecmp(value, "on") == 0 || strcasecmp(value, "true") == 0) {
    state = true;
    return true;
  }
  if (strcasecmp(value, "0") == 0 || strcasecmp(value, "off") == 0 || strcasecmp(value, "false") == 0) {
    state = false;
    return true;
  }
  return false;
}

/**
 * *******************************************************************
 * @brief   get the command topic name of a GPIO output
 * @param   output, lang
 * @return  topic description
 * *******************************************************************/
const char *gpioOutputCommandTopic(e_gpioOutput output, int lang) {
  if (lang < 0 || lang >= MAX_LANG) {
    lang = 0;
  }
  if (output == GPIO_OUT_33) {
    return KM_CFG_TOPIC::GPIO33[lang];
  }
  return KM_CFG_TOPIC::GPIO32[lang];
}

/**
 * *******************************************************************
 * @brief   get the status topic name of a GPIO output
 * @param   output, lang
 * @return  topic description
 * *******************************************************************/
const char *gpioOutputStatusTopic(e_gpioOutput output, int lang) {
  if (lang < 0 || lang >= MAX_LANG) {
    lang = 0;
  }
  if (output == GPIO_OUT_33) {
    return KM_STAT_TOPIC::GPIO33[lang];
  }
  return KM_STAT_TOPIC::GPIO32[lang];
}

/**
 * *******************************************************************
 * @brief   check whether a topic is a GPIO output command topic
 * @param   topic, output
 * @return  true if the topic controls this output
 * *******************************************************************/
bool isGpioOutputCommandTopic(const char *topic, e_gpioOutput output) {
  if (topic == nullptr || !isValidOutput(output)) {
    return false;
  }

  // Both language variants are subscribed because the MQTT language can be
  // changed in the web UI without reconnecting to the broker.
  for (int lang = 0; lang < MAX_LANG; lang++) {
    char expectedTopic[256];
    int written = snprintf(expectedTopic, sizeof(expectedTopic), "%s/setvalue/%s", config.mqtt.topic,
                           gpioOutputCommandTopic(output, lang));
    if (written >= 0 && written < static_cast<int>(sizeof(expectedTopic)) && strcasecmp(topic, expectedTopic) == 0) {
      return true;
    }
  }
  return false;
}

/**
 * *******************************************************************
 * @brief   publish the MQTT status of a GPIO output
 * @param   output
 * @return  none
 * *******************************************************************/
void publishGpioOutputStatus(e_gpioOutput output) {
  if (!isValidOutput(output)) {
    return;
  }

  char value[2] = {getGpioOutputState(output) ? '1' : '0', '\0'};
  km271Msg(KM_TYP_STATUS, gpioOutputStatusTopic(output, config.mqtt.lang), value);
}

/**
 * *******************************************************************
 * @brief   publish the MQTT status of both GPIO outputs
 * @param   none
 * @return  none
 * *******************************************************************/
void publishAllGpioOutputStatus() {
  publishGpioOutputStatus(GPIO_OUT_32);
  publishGpioOutputStatus(GPIO_OUT_33);
}
