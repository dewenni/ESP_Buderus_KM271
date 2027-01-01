// Host replay of the production GPIO logic. No ESP, broker or Pushover requests.
#include <config.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

s_config config;
bool setupMode;
static uint32_t ticks;
static int level, configured;
static bool connected;
static std::vector<std::string> states, pushes;
static uint32_t millis() { return ticks; }
using gpio_num_t = int;
struct gpio_config_t { uint64_t pin_bit_mask; int mode; };
constexpr int GPIO_MODE_INPUT = 1, ESP_OK = 0;
static int gpio_config(gpio_config_t *pins) {
  assert(pins->pin_bit_mask == (1ULL << config.alarm.gpio) && pins->mode == GPIO_MODE_INPUT);
  ++configured;
  return ESP_OK;
}
static int gpio_get_level(int pin) { assert(pin == config.alarm.gpio); return level; }
static bool mqttIsConnected() { return connected; }
static const s_cfg_mqtt &mqttGetConnectionConfig() { return config.mqtt; }
static void mqttPublish(const char *topic, const char *payload, bool retain) {
  assert(retain && !strcmp(topic, "boiler/alarm/external_input"));
  states.emplace_back(payload);
}
static void addPushoverMsg(const char *msg) { pushes.emplace_back(msg); }
#define ESP_LOGE(...) ((void)0)
#define ESP_LOGW(...) ((void)0)
#define ESP_LOGI(...) ((void)0)
#include "alarmInput.cpp"

static void sample(uint32_t now, int high) {
  ticks = now;
  level = high;
  cyclicAlarmInput();
}
int main() {
  config.mqtt.enable = config.pushover.enable = config.alarm.pushover = connected = true;
  strcpy(config.mqtt.topic, "boiler");
  strcpy(config.alarm.name, "Tank");
  setupAlarmInput(false);
  assert(!configured && alarmInputState() == AlarmState::Disabled);
  publishAlarmInput();
  assert(states.back().empty());
  config.alarm.gpio = CONFIG_IDF_TARGET_ESP32S3 ? 19 : 6;
  setupAlarmInput(false);
  assert(!configured && alarmInputState() == AlarmState::Invalid);
  config.alarm.gpio = CONFIG_IDF_TARGET_ESP32S3 ? 7 : 34;
  setupAlarmInput(true);
  assert(!configured && alarmInputState() == AlarmState::Invalid);
  setupMode = true;
  setupAlarmInput(false);
  assert(!configured && alarmInputState() == AlarmState::Disabled);
  setupMode = false;
  setupAlarmInput(false); // Low and already active at boot
  publishAlarmInput();
  assert(configured == 1 && states.back() == "None");
  sample(499, 0);
  assert(pushes.empty());
  sample(500, 0);
  assert(states.back() == "1" && pushes.size() == 1 && pushes.back().find("Tank\nAlarm aktiv") == 0);
  sample(600, 1);
  sample(1099, 0);
  sample(2000, 0);
  assert(pushes.size() == 1);
  publishAlarmInput(); // reconnect
  assert(states.size() == 4 && states.back() == "1" && pushes.size() == 1);
  sample(UINT32_MAX - 100, 1);
  sample(398, 1);
  assert(states.back() == "1");
  sample(399, 1);
  assert(states.back() == "0" && pushes.size() == 2 && pushes.back().find("Alarm beendet") != std::string::npos);
  config.alarm.active_low = false;
  config.alarm.debounce_ms = 0;
  level = 0;
  setupAlarmInput(false);
  cyclicAlarmInput();
  assert(states.size() == 6 && states.back() == "0" && pushes.size() == 2);
  connected = false;
  sample(401, 1);
  assert(states.size() == 6 && pushes.size() == 3);
  connected = true;
  publishAlarmInput();
  assert(states.back() == "1" && pushes.size() == 3);
  config.alarm.pushover = false;
  setupAlarmInput(false);
  sample(402, 1);
  sample(403, 0);
  assert(states.back() == "0" && pushes.size() == 3);
  config.alarm.name[0] = 0;
  config.alarm.pushover = true;
  config.lang = 1;
  config.mqtt.lang = 0;
  setupAlarmInput(false);
  assert(strcmp(alarmInputName(0), "Externer Alarm") == 0);
  sample(404, 1);
  assert(pushes.back().find("External alarm\nAlarm active") == 0);
}
