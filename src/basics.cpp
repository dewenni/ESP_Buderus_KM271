#include <ETH.h>
#include <WiFiMgn.h>
#include <basics.h>

#ifndef ETH_PHY_ADDR_AUTO
#define ETH_PHY_ADDR_AUTO -1
#endif

/* P R O T O T Y P E S ********************************************************/
void ntpSetup();

/* D E C L A R A T I O N S ****************************************************/
s_eth eth; // global ETH Informations

static const char *TAG = "SETUP"; // LOG TAG

// ESP.getSketchSize() verifies the image. Read it before networking/OTA starts,
// then use this immutable snapshot for WebUI, MQTT and Telnet.
static s_firmwareInfo firmwareInfo;

void initFirmwareInfo() {
  firmwareInfo.size = ESP.getSketchSize();
  firmwareInfo.capacity = ESP.getFreeSketchSpace(); // OTA partition size
  firmwareInfo.usagePercent = firmwareInfo.capacity ? firmwareInfo.size * 100.0f / firmwareInfo.capacity : 0.0f;
}

const s_firmwareInfo &getFirmwareInfo() { return firmwareInfo; }

/**
 * *******************************************************************
 * @brief   Setup for NTP Server
 * @param   none
 * @return  none
 * *******************************************************************/
void ntpSetup() {
  // ESP32 seems to be a little more complex:
  configTime(0, 0,
             config.ntp.server); // 0, 0 because we will use TZ in the next line
  setenv("TZ", config.ntp.tz,
         1); // Set environment variable with your time zone
  tzset();
}

void onEthEvent(arduino_event_id_t event, arduino_event_info_t info) {
  switch (event) {
  case ARDUINO_EVENT_ETH_START:
    ESP_LOGI(TAG, "ETH Started");
    // set eth hostname here
    ETH.setHostname(config.eth.hostname);
    break;
  case ARDUINO_EVENT_ETH_CONNECTED:
    ESP_LOGI(TAG, "ETH Connected");
    break;
  case ARDUINO_EVENT_ETH_GOT_IP:
    eth.connected = true;
    snprintf(eth.ipAddress, sizeof(eth.ipAddress), "%s", ETH.localIP().toString().c_str());
    ESP_LOGI(TAG, "ETH Got IP: '%s'\n", eth.ipAddress);
    break;
  case ARDUINO_EVENT_ETH_LOST_IP:
    ESP_LOGI(TAG, "ETH Lost IP");
    eth.connected = false;
    break;
  case ARDUINO_EVENT_ETH_DISCONNECTED:
    ESP_LOGI(TAG, "ETH Disconnected");
    eth.connected = false;
    break;
  case ARDUINO_EVENT_ETH_STOP:
    ESP_LOGI(TAG, "ETH Stopped");
    eth.connected = false;
    break;
  default:
    break;
  }
}

/**
 * *******************************************************************
 * @brief   Setup for general Ethernet Function
 * @param   none
 * @return  none
 * *******************************************************************/
/**
 * @brief  map the stored chip selection to the Arduino ETH type
 * @return false if the chip is not supported by this build / chip
 */
static bool ethTypeFromConfig(uint8_t sel, eth_phy_type_t &type, const char *&name) {
  switch (sel) {
#if CONFIG_ETH_USE_ESP32_EMAC
  case ETH_SEL_LAN8720: type = ETH_PHY_LAN8720; name = "LAN8720"; return true;
#endif
  case ETH_SEL_W5500: type = ETH_PHY_W5500; name = "W5500"; return true;
  default: return false;
  }
}

#if CONFIG_ETH_USE_ESP32_EMAC
/**
 * @brief  LAN8720 via the internal EMAC (RMII). The RMII data pins are fixed
 *         (GPIO 19/21/22/25/26/27, clock on GPIO 0/16/17); MDC, MDIO,
 *         power pin, PHY address and clock mode are configurable.
 */
static bool beginRMII(eth_phy_type_t type, const char *name) {
  static const eth_clock_mode_t clkModes[] = {ETH_CLOCK_GPIO0_IN, ETH_CLOCK_GPIO0_OUT, ETH_CLOCK_GPIO16_OUT, ETH_CLOCK_GPIO17_OUT};
  if (config.eth.gpio_mdc < 0 || config.eth.gpio_mdio < 0 || config.eth.clk_mode < 0 || config.eth.clk_mode > 3) {
    ESP_LOGE(TAG, "ETH %s: MDC, MDIO and RMII clock must be configured", name);
    return false;
  }
  eth_clock_mode_t clk = clkModes[config.eth.clk_mode];
  int32_t addr = config.eth.phy_addr < 0 ? ETH_PHY_ADDR_AUTO : config.eth.phy_addr;
  ESP_LOGI(TAG, "ETH %s: RMII, addr %d, MDC %d, MDIO %d, power %d, clk mode %d", name, config.eth.phy_addr, config.eth.gpio_mdc,
           config.eth.gpio_mdio, config.eth.gpio_power, config.eth.clk_mode);
  return ETH.begin(type, addr, config.eth.gpio_mdc, config.eth.gpio_mdio, config.eth.gpio_power, clk);
}
#endif

/**
 * @brief  W5500 on SPI3 using the native ESP-IDF SPI driver.
 */
static bool beginSPI(eth_phy_type_t type, const char *name) {
  // KM271-WiFi: W5500 RST (J7.6) is routed through the I2C level shifter (PCA9306).
  // Enable it before ETH.begin(), otherwise the reset pulse does not reach the W5500.
  if (config.eth.lvl_shift_en && config.eth.gpio_lvl_shift >= 0) {
    pinMode(config.eth.gpio_lvl_shift, OUTPUT);
    digitalWrite(config.eth.gpio_lvl_shift, HIGH);
  }

  pinMode(config.eth.gpio_irq, INPUT_PULLUP);
  pinMode(config.eth.gpio_rst, OUTPUT);

  // Let ETH initialize the bus; do not also call Arduino SPI.begin() on it.
  ESP_LOGI(TAG, "ETH %s: native ESP-IDF SPI, %d MHz", name, config.eth.spi_mhz);
  return ETH.begin(type, 1, config.eth.gpio_cs, config.eth.gpio_irq, config.eth.gpio_rst, SPI3_HOST, config.eth.gpio_sck,
                   config.eth.gpio_miso, config.eth.gpio_mosi, (uint8_t)config.eth.spi_mhz);
}

void setupETH() {

  Network.onEvent(onEthEvent);

  eth_phy_type_t type;
  const char *name = "";
  if (!ethTypeFromConfig(config.eth.phy_type, type, name)) {
    ESP_LOGE(TAG, "ETH chip %d is not supported on this ESP32 / build", config.eth.phy_type);
    return;
  }

  bool ok = false;
  if (ethIsRmii(config.eth.phy_type)) {
#if CONFIG_ETH_USE_ESP32_EMAC
    ok = beginRMII(type, name);
#endif
  } else {
    ok = beginSPI(type, name);
  }

  if (!ok) {
    ESP_LOGE(TAG, "ETH initialization failed (%s)", name);
    return;
  }

  if (config.eth.static_ip) {
    ETH.config(IPAddress(config.eth.ipaddress), IPAddress(config.eth.gateway), IPAddress(config.eth.subnet), IPAddress(config.eth.dns));
  }
}

/**
 * *******************************************************************
 * @brief   Call all basic Setup functions at once
 * @param   none
 * @return  none
 * *******************************************************************/
void basicSetup() {

  // check internal restart reason
  EspSysUtil::RestartReason::readLocal();

  // WiFi
  setupWiFi();

  // Ethernet
  if (config.eth.enable) {
    setupETH();
  }

  // NTP
  ntpSetup();
}

/**
 * *******************************************************************
 * @brief   Send WiFi Information in JSON format via MQTT
 * @param   none
 * @return  none
 * *******************************************************************/
void sendETHInfo() {
  ETH.desc();

  eth.fullDuplex = ETH.fullDuplex();
  eth.linkUp = ETH.linkUp();
  eth.linkSpeed = ETH.linkSpeed();

  JsonDocument ethJSON;
  ethJSON["ip"] = eth.ipAddress;
  ethJSON["status"] = eth.connected ? "connected" : "disconnected";
  ethJSON["link_up"] = eth.linkUp ? "active" : "inactive";
  ethJSON["link_speed"] = eth.linkSpeed;
  ethJSON["full_duplex"] = eth.linkUp ? "full-duplex" : "---";
  ethJSON["date_time"] = EspStrUtil::getDateTimeString();

  char sendEthJSON[255];
  serializeJson(ethJSON, sendEthJSON);
  mqttPublish(addTopic("/eth"), sendEthJSON, false);

  mqttPublish(addTopic("/status"), "online", false);
}

/**
 * *******************************************************************
 * @brief   build sysinfo structure and send it via mqtt
 * @param   none
 * @return  none
 * *******************************************************************/
void sendSysInfo() {
  if (EspSysUtil::OTA::getInstance().isActive()) return;

  // Uptime and restart reason
  char uptimeStr[64];
  getUptime(uptimeStr, sizeof(uptimeStr));
  // ESP Heap and Flash usage
  char heap[10];
  snprintf(heap, sizeof(heap), "%.1f %%", (float)(ESP.getHeapSize() - ESP.getFreeHeap()) * 100 / ESP.getHeapSize());
  char flash[10];
  snprintf(flash, sizeof(flash), "%.1f %%", getFirmwareInfo().usagePercent);

  JsonDocument sysInfoJSON;
  sysInfoJSON["uptime"] = uptimeStr;
  sysInfoJSON["restart_reason"] = EspSysUtil::RestartReason::get();
  sysInfoJSON["heap"] = heap;
  sysInfoJSON["flash"] = flash;
  char sendInfoJSON[255] = {'\0'};
  serializeJson(sysInfoJSON, sendInfoJSON);
  mqttPublish(addTopic("/sysinfo"), sendInfoJSON, false);
}

/**
 * *******************************************************************
 * @brief   generate uptime message
 * @param   buffer
 * @param   bufferSize
 * @return  none
 * *******************************************************************/
void getUptime(char *buffer, size_t bufferSize) {
  static unsigned long previousMillis = 0;
  static unsigned long overflowCounter = 0;
  const unsigned long overflowThreshold = 4294967295; // maximum value of an unsigned long

  unsigned long currentMillis = millis();
  if (currentMillis < previousMillis) {
    overflowCounter++;
  }
  previousMillis = currentMillis;

  // calculate total seconds
  unsigned long long totalSeconds = overflowCounter * (overflowThreshold / 1000ULL) + (currentMillis / 1000ULL);

  unsigned long days = totalSeconds / 86400;
  unsigned long hours = (totalSeconds % 86400) / 3600;
  unsigned long minutes = (totalSeconds % 3600) / 60;
  unsigned long seconds = totalSeconds % 60;

  if (days > 0) {
    snprintf(buffer, bufferSize, "%lud %02luh %02lum %02lus", days, hours, minutes, seconds);
  } else if (hours > 0) {
    snprintf(buffer, bufferSize, "%02luh %02lum %02lus", hours, minutes, seconds);
  } else {
    snprintf(buffer, bufferSize, "%lum %lus", minutes, seconds);
  }
}
