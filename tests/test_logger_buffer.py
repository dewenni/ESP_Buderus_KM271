"""Compile actual logger buffers/readers; no device, transport or task scheduling."""
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class LoggerBufferTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which('node'), 'Requires Node.js 18+')
    def test_browser_sources(self):
        subprocess.run(['node', '--test', 'tests/diagnostics.test.cjs'], cwd=ROOT, check=True)

    @unittest.skipUnless(shutil.which('c++'), 'Requires a C++17 compiler with sanitizers')
    def test_both_sources_and_source_switch(self):
        source = (ROOT / 'src/message.cpp').read_text()
        header = (ROOT / 'include/message.h').read_text().replace('#include <Arduino.h>', '#include <cstdint>').replace('#pragma once', '')

        def function(name):
            start = re.search(r'^(?:static )?(?:void|uint32_t|s_logdata \*)' + r'\s*' + name + r'\(', source, re.M).start()
            opening = source.index('{', start)
            depth, end = 1, opening + 1
            while depth:
                depth += (source[end] == '{') - (source[end] == '}')
                end += 1
            return source[start:end]

        code = r'''
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cctype>
HEADER
using TaskHandle_t = const void *;
PENDING
static s_logdata sysLog{}, kmLog{};
static constexpr uint32_t LOG_REVISION_MASK = 0x7fffffffU;
#define portENTER_CRITICAL(x) ((void)0)
#define portEXIT_CRITICAL(x) ((void)0)
namespace EspStrUtil { const char *getDateTimeString() { return "time"; } }
FUNCTIONS
int main() {
  for (e_logTyp type : {SYSLOG, KMLOG}) {
    clearLogBuffer(type);
    LogBatch batch;
    readLogBatch(type, true, 0, batch);
    assert(batch.reset && !batch.more && batch.count == 0);
    uint32_t first = batch.cursor;
    addLogBuffer(type, ""); assert(logRevision(type) == first);
    for (int i = 0; i < MAX_LOG_LINES; ++i) {
      char text[16]; snprintf(text, sizeof(text), "%03d", i); addLogBuffer(type, text);
    }
    assert(getLogBuffer(type)->lastLine == 0 && getLogBuffer(type)->count == MAX_LOG_LINES);
    uint32_t cursor = first;
    unsigned received = 0;
    do {
      readLogBatch(type, received == 0, cursor, batch);
      assert(batch.reset == (received == 0) && batch.count <= LOG_BATCH_LINES);
      for (unsigned i = 0; i < batch.count; ++i) {
        char expected[32]; snprintf(expected, sizeof(expected), "[time]  %03u", received++);
        assert(strcmp(batch.entries[i], expected) == 0);
      }
      cursor = batch.cursor;
    } while (batch.more);
    assert(received == MAX_LOG_LINES && cursor == logRevision(type));
    readLogBatch(type, false, cursor, batch);
    assert(!batch.reset && !batch.more && batch.count == 0);
    addLogBuffer(type, "next");
    readLogBatch(type, false, cursor, batch);
    assert(!batch.reset && batch.count == 1 && strcmp(batch.entries[0], "[time]  next") == 0);
    readLogBatch(type, true, 0, batch);
    assert(batch.reset && strcmp(batch.entries[0], "[time]  001") == 0);
    readLogBatch(type, false, first, batch); assert(batch.reset && batch.more);
    cursor = logRevision(type); clearLogBuffer(type);
    readLogBatch(type, false, cursor, batch);
    assert(batch.reset && batch.count == 0 && !batch.more);
    cursor = batch.cursor; addLogBuffer(type, "after clear");
    readLogBatch(type, false, cursor, batch); assert(!batch.reset && batch.count == 1);
    clearLogBuffer(type); getLogBuffer(type)->revision = LOG_REVISION_MASK;
    cursor = logRevision(type); addLogBuffer(type, "wrapped");
    readLogBatch(type, false, cursor, batch);
    assert(!batch.reset && batch.cursor == (uint32_t(type) << 31) && batch.count == 1);
    char text[MAX_LOG_ENTRY * 2]; memset(text, 'x', sizeof(text)-1); text[sizeof(text)-1] = 0;
    cursor = batch.cursor; addLogBuffer(type, text);
    readLogBatch(type, false, cursor, batch);
    assert(batch.count == 1 && strlen(batch.entries[0]) == MAX_LOG_ENTRY - 1);
  }
  // Matching sequence numbers in different buffers must never mix their entries.
  clearLogBuffer(SYSLOG); clearLogBuffer(KMLOG);
  sysLog.revision = kmLog.revision = 42;
  addLogBuffer(SYSLOG, "system"); addLogBuffer(KMLOG, "km271");
  LogBatch batch;
  readLogBatch(KMLOG, false, logRevision(SYSLOG), batch);
  assert(batch.reset && batch.count == 1 && strcmp(batch.entries[0], "[time]  km271") == 0);
  readLogBatch(SYSLOG, false, batch.cursor, batch);
  assert(batch.reset && batch.count == 1 && strcmp(batch.entries[0], "[time]  system") == 0);
  uint32_t cursor = logRevision(SYSLOG); addLogBuffer(KMLOG, "other source");
  readLogBatch(SYSLOG, false, cursor, batch); assert(!batch.reset && batch.count == 0);
  clearLogBuffer(SYSLOG); clearLogBuffer(KMLOG);
  int wifiTask = 0, appTask = 0;
  captureLogFragment("\033[31mE (123) wifi: ", &wifiTask, "time");
  captureLogFragment("I (124) MQTT: ", &appTask, "time");
  addLogBuffer(KMLOG, "  I (123) boiler (status)");
  clearLogBuffer(KMLOG);
  addLogBuffer(KMLOG, "  I (123) boiler (status)");
  captureLogFragment("retry (backoff level 1)\n", &appTask, "time");
  captureLogFragment("sta is connecting, cannot set config\033[0m\n\r\n  \n", &wifiTask, "time");
  readLogBatch(SYSLOG, true, 0, batch);
  assert(batch.count == 2);
  assert(strcmp(batch.entries[0], "[time]  I  MQTT: retry (backoff level 1)") == 0);
  assert(strcmp(batch.entries[1], "[time]  E  wifi: sta is connecting, cannot set config") == 0);
  readLogBatch(KMLOG, true, 0, batch);
  assert(batch.count == 1 && strcmp(batch.entries[0], "[time]    I (123) boiler (status)") == 0);
  captureLogFragment("stale", &wifiTask, "time");
  clearLogBuffer(SYSLOG);
  captureLogFragment("fresh\n", &wifiTask, "time");
  readLogBatch(SYSLOG, true, 0, batch);
  assert(batch.count == 1 && strcmp(batch.entries[0], "[time]  fresh") == 0);
  const auto beforePause = logRevision(SYSLOG);
  captureLogFragment("unfinished", &wifiTask, "time");
  setLogRecording(false);
  captureLogFragment("ignored\n", &wifiTask, "time");
  assert(logRevision(SYSLOG) == beforePause);
  const auto beforeKm = logRevision(KMLOG);
  addLogBuffer(KMLOG, "still recording");
  assert(logRevision(KMLOG) != beforeKm);
  setLogRecording(true);
  captureLogFragment("resumed\n", &wifiTask, "time");
  readLogBatch(SYSLOG, false, beforePause, batch);
  assert(batch.count == 1 && !strstr(batch.entries[0], "unfinished") && strstr(batch.entries[0], "resumed"));
  puts("PASS: both logger buffers, 150 rows, bounded batches, overwrite, clear, wrap and source switches.");
}
'''.replace('#include <cassert>', '#include <cassert>\n#include <initializer_list>').replace('HEADER', header).replace('PENDING', source[
    source.index('struct PendingLogLine {'):source.index('// Reserve the high cursor')]
).replace('FUNCTIONS', '\n'.join(function(name) for name in (
            'getLogBuffer', 'storeLogLine', 'setLogRecording', 'captureLogFragment', 'clearLogBuffer', 'logRevision', 'readLogBatch', 'addLogBuffer')))
        with tempfile.TemporaryDirectory(prefix='buderus-logger-') as directory:
            cpp = Path(directory) / 'test.cpp'
            cpp.write_text(code)
            binary = Path(directory) / 'test'
            subprocess.run(['c++', '-std=c++17', '-fsanitize=address,undefined', str(cpp), '-o', str(binary)], check=True)
            subprocess.run([str(binary)], check=True)
