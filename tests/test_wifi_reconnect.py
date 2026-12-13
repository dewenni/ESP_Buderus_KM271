"""Exercise actual WLAN event/retry code with simulated network and timer state."""
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / 'src/WiFiMgn.cpp').read_text()
config = (ROOT / 'include/config.h').read_text()


def function(name):
    start = re.search(r'^static void ' + name + r'\(', source, re.M).start()
    end = source.index('{', start) + 1
    depth = 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end]


code = r'''
#include <atomic>
#include <cassert>
#include <cstdio>
CONFIG_DEFINES
constexpr int WIFI_OFF = 0, WIFI_STA = 1;
struct { bool connected = false; } wifi, eth;
struct Timer {
  bool ready = false;
  void delayReset() { ready = false; }
  bool delayOnTrigger(bool, unsigned interval) { assert(interval == WIFI_RECONNECT); return ready; }
} wifiReconnectTimer;
int wifi_retry = 0;
std::atomic<bool> wifiReconnectPending{false};
bool scanRunning = false;
struct Ota { bool active = false; bool isActive() { return active; } } otaState;
auto &ota = otaState;
struct Wifi {
  unsigned disconnects = 0, resets = 0;
  void disconnect(bool off = false) { ++disconnects; if (off) ++resets; }
  void mode(int) {}
} WiFi;
struct { unsigned reboots = 0; void restart() { ++reboots; } } ESP;
namespace EspSysUtil { struct RestartReason { static void saveLocal(const char *) {} }; }
unsigned stored = 0;
void storeData() { ++stored; }
void yield() {}
void delay(unsigned) {}
unsigned attempts = 0, infos = 0, debugs = 0;
void beginWiFiConnection() { ++attempts; }
using WiFiEvent_t = int;
struct WiFiEventInfo_t { struct { unsigned reason; } wifi_sta_disconnected; };
#define ESP_LOGI(...) (++infos)
#define ESP_LOGD(...) (++debugs)
#define ESP_LOGW(...) ((void)0)
FUNCTIONS
int main() {
  WiFiEventInfo_t info{{201}};
  onWiFiStationDisconnected(0, info);
  checkWiFi();
  assert(infos == 0 && debugs == 1 && attempts == 0);
  wifiReconnectTimer.ready = true; checkWiFi();
  assert(attempts == 1 && wifi_retry == 1 && WiFi.disconnects == 1);
  checkWiFi(); assert(attempts == 1); // no repeated attempt before timer
  onWiFiStationConnected(0, info); wifi.connected = true;
  checkWiFi(); assert(wifi_retry == 0);
  onWiFiStationDisconnected(0, info);
  assert(infos == 1 && wifiReconnectPending.load());
  checkWiFi(); assert(attempts == 2 && wifi_retry == 1);
  onWiFiStationDisconnected(0, info); checkWiFi();
  assert(infos == 1 && attempts == 2); // failed attempts do not log Info or retry immediately
  wifi.connected = true; onWiFiStationDisconnected(0, info);
  ota.active = true; checkWiFi();
  assert(attempts == 2 && wifiReconnectPending.load());
  ota.active = false; scanRunning = true; checkWiFi();
  assert(attempts == 2 && wifiReconnectPending.load());
  scanRunning = false; checkWiFi(); assert(attempts == 3);
  wifiReconnectPending.store(true); eth.connected = true;
  wifiReconnectTimer.ready = true; checkWiFi();
  assert(attempts == 3 && wifi_retry == 0 && !wifiReconnectPending.load());
  eth.connected = false; wifi_retry = WIFI_RETRY_HARD_RESET - 1;
  wifiReconnectTimer.ready = true; checkWiFi();
  assert(attempts == 4 && WiFi.resets == 1);
  wifi_retry = WIFI_RETRY_REBOOT - 1; wifiReconnectTimer.ready = true; checkWiFi();
  assert(ESP.reboots == 1 && stored == 1 && attempts == 4);
  puts("PASS: WLAN state logs, immediate recovery, retry interval, OTA/scan guards, Ethernet and data storage before last-resort reboot.");
}
'''.replace('CONFIG_DEFINES', '\n'.join(re.findall(
    r'^#define WIFI_(?:RECONNECT|RETRY_HARD_RESET|RETRY_REBOOT)\s+\d+', config, re.M
))).replace('FUNCTIONS', '\n'.join(function(name) for name in (
    'onWiFiStationConnected', 'onWiFiStationDisconnected', 'checkWiFi')))
class WifiReconnectTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which('c++'), 'Requires a C++17 compiler')
    def test_disconnect_and_retry(self):
        with tempfile.TemporaryDirectory(prefix='buderus-wifi-') as directory:
            cpp = Path(directory) / 'test.cpp'
            cpp.write_text(code)
            binary = Path(directory) / 'test'
            subprocess.run([shutil.which('c++'), '-std=c++17', str(cpp), '-o', str(binary)], check=True)
            subprocess.run([str(binary)], check=True)


if __name__ == '__main__':
    unittest.main()
