"""Compile actual timer log routing/ring-buffer code; no MQTT broker or device."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

class TimerLoggingTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which('c++'), 'Requires a C++11 compiler')
    def test_timer_log_fits_without_changing_mqtt(self):
        source = (ROOT / 'src/message.cpp').read_text()
        def function(signature, source=source):
            start = source.index(signature)
            opening = source.index('{', start)
            depth, end = 1, opening + 1
            while depth:
                depth += (source[end] == '{') - (source[end] == '}')
                end += 1
            return source[start:end]

        ring = '\n'.join(function(signature) for signature in (
            'static void storeLogLine(', 'void addLogBuffer(', 'void clearLogBuffer(',
            'uint32_t logRevision(', 'void readLogBatch('))
        route = '\n'.join(function(signature) for signature in (
            'void pauseKmLog(', 'void logKmFrame(', 'void km271Feedback(',
            'void km271Alarm(', 'void km271Msg('))
        config = (ROOT / 'src/config.cpp').read_text()
        route += function('void setKmLogMode(', config) + function('void configFinalCheck() {', config)
        harness = r'''
#include <cassert>
#include <cctype>
#include <cstring>
#include <cstdio>
#include <string>
#include <ctime>
#include <cstdlib>
#include <message.h>
static s_logdata kmLog = {}, sysLog = {};
struct PendingLogLine {} pendingLogLines[1];
static uint32_t rawCopies = 0;
static uint32_t now = 1796068400U; // 30.11.2026 19:53:20 UTC
static uint32_t logTimestamp() { return now; }
#define KM_RX_BUF_LEN 20
static constexpr uint32_t LOG_REVISION_MASK = 0x7fffffffU;
#define portENTER_CRITICAL(x) ((void)0)
#define portEXIT_CRITICAL(x) ((void)0)
s_logdata *getLogBuffer(e_logTyp typ) { return typ == SYSLOG ? &sysLog : typ == KMLOG ? &kmLog : nullptr; }
#include <config.h>
s_config config = {};
constexpr int MAX_LANG = 2;
#define constrain(x,lo,hi) ((x)<(lo)?(lo):((x)>(hi)?(hi):(x)))
void setLogRecording(bool) {}
void setLogLevel(uint8_t) {}
static std::string push;
void addPushoverMsg(const char *text) {push = text;}
static struct {bool km271Stream = true;} telnetIF;
static struct {std::string value; void println(const char *text) {value = text;}} telnet;
static std::string mqttTopic, mqttValue;
static bool mqttRetained;
static void mqttPublish(const char *topic, const char *value, bool retained) { mqttTopic = topic; mqttValue = value; mqttRetained = retained; }
void km271GetAlarmText(uint8_t, char *text, unsigned int size, uint8_t language) {
  snprintf(text, size, "%s", language ? "translated alarm EN" : "übersetzter Alarm DE");
}
'''
        checks = r'''
int main() {
  setenv("TZ", "UTC", 1); tzset();
  for (int legacy : {-1, 0, 1, 3, 4, 5, 99}) {
    config.log.enable = true;
    config.log.filter = legacy;
    configFinalCheck();
    assert(!config.log.enable && config.log.filter == LOG_FILTER_VALUES);
  }
  config.mqtt.enable = config.mqtt.config_retain = true;
  strcpy(config.mqtt.topic, "buderus");
  config.pushover.enable = true;
  config.pushover.filter = MSG_FILTER_INFO;
  setKmLogMode(LOG_FILTER_VALUES);
  const char *alarmLabels[] = {"Alarm DE", "Alarm EN"};
  for (int configLanguage = 0; configLanguage < 2; ++configLanguage) {
    for (int mqttLanguage = 0; mqttLanguage < 2; ++mqttLanguage) {
      config.lang = configLanguage;
      config.mqtt.lang = mqttLanguage;
      km271Feedback("feedback DE", "feedback EN");
      assert(mqttTopic == "buderus/message");
      assert(mqttValue == (mqttLanguage ? "feedback EN" : "feedback DE") && !mqttRetained);
      assert(push == (configLanguage ? "Message: feedback EN" : "Meldung: feedback DE"));

      config.pushover.filter = MSG_FILTER_ALARM;
      push = "feedback ignored by alarm filter";
      km271Feedback("feedback DE", "feedback EN");
      assert(push == "feedback ignored by alarm filter");
      config.pushover.filter = MSG_FILTER_INFO;
      km271Alarm(0, alarmLabels, "alarm value", true);
      assert(mqttTopic == (mqttLanguage ? "buderus/alarm/Alarm EN" : "buderus/alarm/Alarm DE"));
      assert(mqttValue == "alarm value" && !mqttRetained);
      const char *activeAlarm = configLanguage == mqttLanguage
                                    ? (configLanguage ? "Alarm EN = alarm value" : "Alarm DE = alarm value")
                                    : (configLanguage ? "Alarm EN = translated alarm EN" : "Alarm DE = übersetzter Alarm DE");
      assert(push == activeAlarm);

      for (int filter : {MSG_FILTER_ALARM, MSG_FILTER_INFO}) {
        config.pushover.filter = filter;
        km271Alarm(0, alarmLabels, "alarm value", true);
        assert(push == activeAlarm);
        push = "unchanged after acknowledgement";
        km271Alarm(0, alarmLabels, "alarm value", false);
        assert(push == "unchanged after acknowledgement");
      }
    }
  }
  config.pushover.filter = MSG_FILTER_INFO;
  config.lang = 1;
  config.mqtt.lang = 0;
  config.mqtt.enable = false;
  mqttTopic = "unchanged topic";
  mqttValue = "unchanged value";
  push.clear();
  km271Feedback("feedback DE", "feedback EN");
  assert(mqttTopic == "unchanged topic" && mqttValue == "unchanged value");
  assert(push == "Message: feedback EN");
  km271Alarm(0, alarmLabels, "alarm value", true);
  assert(mqttTopic == "unchanged topic" && mqttValue == "unchanged value");
  assert(push == "Alarm EN = translated alarm EN");
  config.mqtt.enable = true;
  km271Msg(KM_TYP_SENSOR, "sensor", "20");
  assert(mqttTopic == "buderus/sensor/sensor" && kmLog.count == 0 && telnet.value.empty());
  uint8_t bytes[43] = {0x80, 0, 0x10, 0x10, 0x03, 0xFF};
  logKmFrame("RX", bytes, 6);
  assert(kmLog.count == 0 && telnet.value.empty());
  km271Msg(KM_TYP_STATUS, "HK1", "42");
  assert(kmLog.count == 1 && telnet.value == "Status: HK1 = 42");
  setKmLogMode(LOG_FILTER_RAW);
  configFinalCheck();
  assert(config.log.enable && config.log.filter == LOG_FILTER_RAW && kmLog.count == 0);
  logKmFrame("RX", bytes, 6);
  assert(kmLog.count == 1 && telnet.value == "RX 80 00 10 10 03 FF");
  assert(mqttTopic == "buderus/status/HK1");
  LogBatch batch;
  readLogBatch(KMLOG, true, 0, batch);
  const auto cursor = batch.cursor, notice = logRevision(KMLOG);
  now = 1798762332U; // 01.01.2027 00:12:12 UTC
  for (int i = 1; i < 124; ++i) logKmFrame("RX", bytes, 6);
  assert(logRevision(KMLOG) != notice && kmLog.count == 1);
  readLogBatch(KMLOG, false, cursor, batch);
  assert(!batch.reset && !batch.more && batch.replace == 1 && batch.count == 1 && batch.cursor == cursor);
  assert(!strcmp(batch.entries[0], "01.01 00:12:12  RX 80 00 10 10 03 FF × 124"));
  assert(telnet.value == "RX 80 00 10 10 03 FF");
  pauseKmLog();
  telnetIF.km271Stream = false;
  logKmFrame("TX", bytes, 1);
  assert(kmLog.count == 1 && telnet.value == "RX 80 00 10 10 03 FF");
  setKmLogMode(LOG_FILTER_RAW);
  km271Msg(KM_TYP_CONFIG, "HK1", "43");
  km271Msg(KM_TYP_STATUS, "HK1", "42");
  assert(kmLog.count == 1);
  logKmFrame("RX", bytes, 6); // Resuming starts a new run.
  logKmFrame("TX", bytes, 6);
  logKmFrame("RX!", bytes, 6);
  logKmFrame("RX", bytes, 6);
  readLogBatch(KMLOG, false, cursor, batch); // Reader missed repeats before a change.
  assert(!batch.reset && batch.replace == 1 && batch.count == 5 && kmLog.count == 5);
  assert(strstr(batch.entries[0], " × 124") && !strstr(batch.entries[4], " × "));
  clearLogBuffer(KMLOG);
  logKmFrame("RX", bytes, 6);
  assert(kmLog.count == 1 && !strstr(kmLog.buffer[0].text, " × "));
  clearLogBuffer(KMLOG);
  bytes[42] = 0xAB;
  logKmFrame("RX!", bytes, sizeof(bytes));
  assert(kmLog.count == 3 && strstr(kmLog.buffer[2].text, "RX!+") && strstr(kmLog.buffer[2].text, " AB"));
  logKmFrame("RX!", bytes, sizeof(bytes));
  assert(kmLog.count == 3 && strstr(kmLog.buffer[2].text, " AB × 2"));
  bytes[42] = 0xAC;
  logKmFrame("RX!", bytes, sizeof(bytes));
  assert(kmLog.count == 6 && !strstr(kmLog.buffer[3].text, " × ") && strstr(kmLog.buffer[5].text, " AC"));
  clearLogBuffer(KMLOG);
  for (int i = 0; i < MAX_LOG_LINES; ++i) {
    bytes[0] = i;
    logKmFrame("RX", bytes, 6);
  }
  assert(kmLog.lastLine == 0);
  logKmFrame("RX", bytes, 6);
  assert(kmLog.lastLine == 0 && strstr(kmLog.buffer[MAX_LOG_LINES - 1].text, " × 2"));
  telnetIF.km271Stream = true;
  now = 1796068400U;
  setKmLogMode(LOG_FILTER_VALUES);
  assert(kmLog.count == 0);
  const char *values[] = {
    "SP40: Sun 24:00  (Off)  | SP41: Sun 24:00  (Off)  | SP42: Sun 24:00  (Off) ",
    "SP40: So 24:00  (Aus)  | SP41: So 24:00  (Aus)  | SP42: So 24:00  (Aus) ",
    "SP40: -- | SP41: -- | SP42: --"
  };
  for (int language = 0; language < 2; ++language) for (int hc = 1; hc <= 2; ++hc) for (int block = 1; block <= 14; ++block) for (const char *value : values) {
    char topic[20], alias[12];
    snprintf(topic, sizeof(topic), language ? "hc%d_timer%02d" : "HK%d_Timer%02d", hc, block);
    snprintf(alias, sizeof(alias), language ? "hc%d_T%02d" : "HK%d_T%02d", hc, block);
    std::string compact;
    for (const char *p = value; *p; ++p) if (*p != ' ') compact += *p;
    std::string expected = std::string("Config: ") + alias + "=" + compact;
    assert(expected.size() <= 74);
    const int line = kmLog.lastLine;
    km271Msg(KM_TYP_CONFIG, topic, value);
    assert(std::string(kmLog.buffer[line].text) == expected);
    assert(telnet.value == expected);
    assert(mqttTopic == std::string("buderus/config/") + topic);
    assert(mqttValue == value && mqttRetained);
  }
  km271Msg(KM_TYP_CONFIG, "hc1_day_temp", "20.0 C");
  assert(telnet.value == "Config: hc1_day_temp = 20.0 C");
  config.log.enable = false;
  const int line = kmLog.lastLine;
  km271Msg(KM_TYP_CONFIG, "hc1_timer01", values[0]);
  assert(kmLog.lastLine == line && telnet.value.find("hc1_T01=") != std::string::npos);
}
'''
        with tempfile.TemporaryDirectory() as directory:
            temp = Path(directory)
            (temp / 'Arduino.h').write_text('#pragma once\n#include <cstdint>\n')
            (temp / 'logging.cpp').write_text(harness + ring + route + checks)
            binary = temp / 'logging'
            subprocess.run([shutil.which('c++'), '-std=c++11', '-Wall', '-Wextra', '-I', str(temp), '-I', str(ROOT / 'include'), str(temp / 'logging.cpp'), '-o', str(binary)], check=True)
            subprocess.run([str(binary)], check=True)
