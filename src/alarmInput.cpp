#include <alarmInput.h>
#include <config.h>
#include <driver/gpio.h>
#include <message.h>
#include <mqtt.h>
#include <time.h>

// GPIO edits are applied together on restart. Never poll a newly edited pin
// before checking its assignment against all other peripherals.
static s_cfg_alarm input;
static AlarmState state = AlarmState::Disabled;
static bool candidate;
static uint32_t candidateSince;
static char since[24];

AlarmState alarmInputState() { return state; }
int alarmInputPin() { return input.gpio; }
bool alarmInputActiveLow() { return input.active_low; }
const char *alarmInputSince() { return since; }
const char *alarmInputName(uint8_t language) {
  return input.name[0] ? input.name : (language ? "External alarm" : "Externer Alarm");
}

static bool allowedPin(int pin) {
  // Leave the serial console, flash/PSRAM bus and native USB alone.
#if CONFIG_IDF_TARGET_ESP32S3
  return (pin >= 1 && pin <= 18) || pin == 21 || (pin >= 37 && pin <= 42) || (pin >= 45 && pin <= 48);
#else
  return pin == 2 || pin == 4 || pin == 5 || (pin >= 12 && pin <= 19) || (pin >= 21 && pin <= 23) ||
         (pin >= 25 && pin <= 27) || (pin >= 32 && pin <= 39);
#endif
}

static bool readActive() {
  const bool high = gpio_get_level(static_cast<gpio_num_t>(input.gpio));
  return input.active_low ? !high : high;
}

void setupAlarmInput(bool pinInUse) {
  input = config.alarm;
  state = AlarmState::Disabled;
  since[0] = 0;
  if (setupMode || input.gpio == -1) return;
  state = AlarmState::Invalid;
  if (pinInUse || !allowedPin(input.gpio)) {
    ESP_LOGE("ALARM", "GPIO %d unavailable or already assigned", input.gpio);
    return;
  }
  gpio_config_t pins{};
  pins.pin_bit_mask = 1ULL << input.gpio;
  pins.mode = GPIO_MODE_INPUT; // The external circuit defines the idle level.
  if (gpio_config(&pins) != ESP_OK) {
    ESP_LOGE("ALARM", "Could not configure GPIO %d", input.gpio);
    return;
  }
  state = AlarmState::Pending;
  candidate = readActive();
  candidateSince = millis();
}

void publishAlarmInput() {
  if (!config.mqtt.enable || !mqttIsConnected()) return;
  const auto &connection = mqttGetConnectionConfig();
  if (!connection.topic[0]) return;
  char topic[sizeof(connection.topic) + sizeof("/alarm/external_input")];
  snprintf(topic, sizeof(topic), "%s/alarm/external_input", connection.topic);
  // Clear a stale retained value on disable. Unknown is never an all-clear.
  const char *payload = state == AlarmState::Disabled ? "" : state == AlarmState::Active ? "1" :
                        state == AlarmState::Clear ? "0" : "None";
  mqttPublish(topic, payload, true);
}

void cyclicAlarmInput() {
  if (state == AlarmState::Disabled || state == AlarmState::Invalid) return;
  const uint32_t now = millis();
  const bool active = readActive();
  if (active != candidate) {
    candidate = active;
    candidateSince = now;
  }
  const AlarmState next = active ? AlarmState::Active : AlarmState::Clear;
  if (state == next || now - candidateSince < input.debounce_ms) return;
  const bool initial = state == AlarmState::Pending;
  state = next;
  publishAlarmInput();
  if (initial && !active) return;

  char timestamp[24] = {};
  const time_t clock = time(nullptr);
  struct tm local;
  if (localtime_r(&clock, &local) && local.tm_year + 1900 >= 2021) // Ignore the unsynchronized boot clock (1970).
    strftime(timestamp, sizeof(timestamp), "%d.%m.%Y %H:%M:%S", &local);
  snprintf(since, sizeof(since), "%s", active && !initial ? timestamp : "");
  const char *eventEn = active ? "Alarm active" : "Alarm cleared";
  if (active) ESP_LOGW("ALARM", "%s - %s", alarmInputName(1), eventEn);
  else ESP_LOGI("ALARM", "%s - %s", alarmInputName(1), eventEn);
  if (input.pushover && config.pushover.enable) {
    const char *event = config.lang ? eventEn : (active ? "Alarm aktiv" : "Alarm beendet");
    char message[128];
    snprintf(message, sizeof(message), "%s\n%s%s%s", alarmInputName(config.lang), event, timestamp[0] ? "\n" : "", timestamp);
    addPushoverMsg(message);
  }
}
