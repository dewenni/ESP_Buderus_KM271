#pragma once
#include <message.h>
#include <stdint.h>
/*-------------------------------------------------------------------------------
General Configuration
--------------------------------------------------------------------------------*/
#define VERSION "v6.1.1" // internal program version

#define WIFI_RECONNECT 30000 // Delay between wifi reconnection tries
#define MQTT_RECONNECT 10000 // Delay between mqtt reconnection tries

// Network outages must not turn into reboot loops - see checkWiFi() and
// mqttCyclic(). Retries continue indefinitely; these only bound the backoff
// and the last-resort WiFi restart.
#define MQTT_RETRY_MAX 6         // caps the mqtt backoff at MQTT_RECONNECT * 6 = 60 s
#define WIFI_RETRY_HARD_RESET 10 // every ~5 min of failure, tear the WiFi stack down before retrying
#define WIFI_RETRY_REBOOT 60     // after ~30 min of continuous failure, reboot as a last resort

enum e_MsgFltTyp {
  MSG_FILTER_ALARM = 0, // only alarms
  MSG_FILTER_INFO = 1,  // alarm + info messages
};

enum e_LogFltTyp {
  LOG_FILTER_ALARM = 0,   // only alarms
  LOG_FILTER_INFO = 1,    // alarm + info messages
  LOG_FILTER_VALUES = 2,  // logamatic values
  LOG_FILTER_UNKNOWN = 3, // only unknown messages
  LOG_FILTER_DEBUG = 4,   // filtered debug messages
  LOG_FILTER_SYSTEM = 5,  // filtered debug messages
};

struct s_cfg_oilmeter {
  bool use_hardware_meter;
  bool use_virtual_meter = false;
  float consumption_kg_h = 2.0;
  float oil_density_kg_l = 0.85;
  int pulse_per_liter = 50;
  int debounce_time = 500;
  double virt_calc_offset = 0;
};

struct s_cfg_km271 {
  bool use_hc1;
  bool use_hc2;
  bool use_ww;
  bool use_alarmMsg;
  bool use_solar;
};

struct s_cfg_wifi {
  char ssid[128];
  char password[128];
  char hostname[128];
  bool power_save = true;
  bool static_ip = false;
  char ipaddress[17];
  char subnet[17];
  char gateway[17];
  char dns[17];
  char bssid[18];
};

// Ethernet chip selection (config.eth.phy_type). Stored in config.json:
// only append new values, never renumber.
enum ETH_PHY_SEL : uint8_t {
  ETH_SEL_W5500 = 0,   // SPI
  ETH_SEL_LAN8720 = 1, // RMII (internal EMAC, ESP32 only)
  ETH_SEL_MAX = ETH_SEL_LAN8720
};
inline bool ethIsRmii(uint8_t sel) { return sel == ETH_SEL_LAN8720; }

struct s_cfg_eth {
  bool enable = false;
  uint8_t phy_type = ETH_SEL_W5500;
  char hostname[128];
  bool static_ip = false;
  char ipaddress[17];
  char subnet[17];
  char gateway[17];
  char dns[17];
  int gpio_sck;
  int gpio_mosi;
  int gpio_miso;
  int gpio_cs;
  int gpio_irq;
  int gpio_rst;
  bool lvl_shift_en = false; // drive the enable pin of a level shifter (e.g. PCA9306) in front of W5500 RST
  int gpio_lvl_shift;
  // LAN8720 (RMII, ESP32 only) - all unset by default (-1)
  // WT32-ETH01: addr 1, MDC 23, MDIO 18, power 16, clk 0 (GPIO0_IN)
  int phy_addr = -1;     // -1 = auto detect, 0..31 fixed
  int gpio_mdc = -1;     // required
  int gpio_mdio = -1;    // required
  int gpio_power = -1;   // -1 = no power/oscillator enable pin
  int8_t clk_mode = -1;  // required: 0=GPIO0_IN, 1=GPIO0_OUT, 2=GPIO16_OUT, 3=GPIO17_OUT
  // W5500 (SPI)
  int spi_mhz = 8;
};

struct s_cfg_mqtt {
  bool enable;
  char server[128];
  char user[128];
  char password[128];
  char topic[128];
  uint16_t port = 1883;
  bool config_retain;
  uint16_t cyclicSendMin;
  int lang;
  bool ha_enable;
  char ha_topic[64];
  char ha_device[32];
};

struct s_cfg_ntp {
  bool enable = true;
  bool auto_sync = false;
  char server[128] = {"de.pool.ntp.org"};
  char tz[128] = {"CET-1CEST,M3.5.0,M10.5.0/3"};
};

struct s_cfg_gpio {
  int led_wifi;
  int led_heartbeat;
  int led_logmode;
  int led_oilcounter;
  int trigger_oilcounter;
  int km271_RX;
  int km271_TX;
};

struct s_cfg_auth {
  bool enable = true;
  char user[64];
  char password[64];
};

struct s_cfg_service {
  bool telnet_enable = false;
  char password[64] = {};
};

struct s_cfg_debug {
  bool enable = true;
  char filter[33];
};

struct s_cfg_log {
  bool enable = true;
  int filter;
  int order;
  int level;
};

struct s_cfg_sensor {
  bool ch1_enable = false;
  char ch1_name[32] = {"sensor1"};
  char ch1_description[32];
#if CONFIG_IDF_TARGET_ESP32S3
  int ch1_gpio = 15; // OneWire on KM271-WiFi v2.0; GPIO18 is KM271 RX
#else
  int ch1_gpio = 18;
#endif
  bool ch2_enable = false;
  char ch2_name[32] = {"sensor2"};
  char ch2_description[32];
#if CONFIG_IDF_TARGET_ESP32S3
  int ch2_gpio = -1; // GPIO19/20 are reserved for native USB
#else
  int ch2_gpio = 19;
#endif
};

struct s_cfg_pushover {
  bool enable;
  char token[64];
  char user_key[64];
  int filter;
};

struct s_cfg_sim {
  bool enable;
};

struct s_config {
  int version;
  int lang;
  s_cfg_sim sim;
  s_cfg_oilmeter oilmeter;
  s_cfg_wifi wifi;
  s_cfg_eth eth;
  s_cfg_mqtt mqtt;
  s_cfg_ntp ntp;
  s_cfg_gpio gpio;
  s_cfg_km271 km271;
  s_cfg_auth auth;
  s_cfg_service service;
  s_cfg_debug debug;
  s_cfg_sensor sensor;
  s_cfg_pushover pushover;
  s_cfg_log log;
};

extern s_config config;
extern bool setupMode;

// Setup credentials are independent of config.json; normal WebUI credentials
// and the separately stored service password have no shared fallback.
const char *devicePassword();
const char *deviceUsername();
const char *servicePassword();
bool serviceAccessEnabled();

void configSetup();
void configCyclic();
void configSaveToFile();
void configLoadFromFile();
void configInitValue();
void configGPIO();
