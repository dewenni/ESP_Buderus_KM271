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
        def function(signature):
            start = source.index(signature)
            opening = source.index('{', start)
            depth, end = 1, opening + 1
            while depth:
                depth += (source[end] == '{') - (source[end] == '}')
                end += 1
            return source[start:end]

        ring = '\n'.join(function(signature) for signature in (
            'static void storeLogLine(', 'void addLogBuffer('))
        route = function('void km271Msg(')
        harness = r'''
#include <cassert>
#include <cctype>
#include <cstring>
#include <cstdio>
#include <string>
#include <message.h>
static s_logdata kmLog = {}, sysLog = {};
static constexpr uint32_t LOG_REVISION_MASK = 0x7fffffffU;
#define portENTER_CRITICAL(x) ((void)0)
#define portEXIT_CRITICAL(x) ((void)0)
s_logdata *getLogBuffer(e_logTyp typ) { return typ == SYSLOG ? &sysLog : typ == KMLOG ? &kmLog : nullptr; }
namespace EspStrUtil { const char *getDateTimeString() { return "30.11.2026 - 19:53:20"; } }
enum { LOG_FILTER_ALARM, LOG_FILTER_INFO, LOG_FILTER_VALUES, LOG_FILTER_UNKNOWN, LOG_FILTER_DEBUG };
enum { MSG_FILTER_ALARM, MSG_FILTER_INFO };
void addPushoverMsg(const char *) {}
static struct { struct {bool enable = true, config_retain = true; const char *topic = "buderus";} mqtt; struct {bool enable = false; int filter = 0;} pushover; struct {bool enable = true; int filter = LOG_FILTER_VALUES;} log; } config;
static struct {bool km271Stream = true;} telnetIF;
static struct {std::string value; void println(const char *text) {value = text;}} telnet;
static std::string mqttTopic, mqttValue;
static bool mqttRetained;
static void mqttPublish(const char *topic, const char *value, bool retained) { mqttTopic = topic; mqttValue = value; mqttRetained = retained; }
'''
        checks = r'''
int main() {
  config.log.filter = LOG_FILTER_INFO;
  km271Msg(KM_TYP_ALARM, "alarm1", "active");
  assert(kmLog.count == 1 && telnet.value == "alarm1 = active");
  km271Msg(KM_TYP_MESSAGE, "connected", "");
  assert(kmLog.count == 2 && telnet.value.find("connected") != std::string::npos);
  config.log.filter = LOG_FILTER_ALARM;
  km271Msg(KM_TYP_MESSAGE, "ignored", "");
  assert(kmLog.count == 2 && telnet.value.find("ignored") == std::string::npos);
  km271Msg(KM_TYP_ALARM, "alarm2", "active");
  assert(kmLog.count == 3 && telnet.value == "alarm2 = active");
  config.log.filter = LOG_FILTER_VALUES;
  const char *timestamp = "[30.11.2026 - 19:53:20]  ";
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
    assert(strlen(timestamp) + expected.size() < MAX_LOG_ENTRY);
    const int line = kmLog.lastLine;
    km271Msg(KM_TYP_CONFIG, topic, value);
    assert(kmLog.buffer[line] == std::string(timestamp) + expected);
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
