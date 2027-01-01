//*****************************************************************************
//
// Title      : optional handling of Oil Meter to measure oil consumtion
// hardware   : Braun HZ5DR / HZ5R / HZ5 (modified with reed contact)
// Remark     : if you dont want to use this, you can disable this in config.h
//*****************************************************************************
#include <EEPROM.h>
#include <basics.h>
#include <config.h>
#include <message.h>
#include <mqtt.h>
#include <nvs.h>
#include <nvs_flash.h>
#include <oilmeter.h>

/* V A R I A B L E S ********************************************************/
static const char *TAG = "OIL";             // LOG TAG
static bool errTriggerGpioNotSet = false;   // flag for error message
static bool errPulsePerLiterNotSet = false; // flag for error message

enum class OilPulseState { WaitForOpen, WaitForClose, WaitForRelease };
static OilPulseState oilPulseState = OilPulseState::WaitForOpen;

#define NVS_NAMESPACE "oilmeter_data"
#define OILCYCLICINFO_TIME 3600000 // 360.000 = 1 hour

muTimer oilTrigger = muTimer();    // timer for debouncing trigger input
muTimer oilCyclicInfo = muTimer(); // timer for cyclic information

/**
 * *******************************************************************
 * @brief   Publish actual Oilmeter values via MQTT
 * @param   none
 * @return  none
 * *******************************************************************/
void sendOilmeter() {
  // publish actual value
  mqttPublish(addTopic("/oilcounter"), EspStrUtil::intToString(data.oilcounter), true);
}

/**
 * *******************************************************************
 * @brief   get actual Oilmeter value
 * @param   none
 * @return  none
 * *******************************************************************/
long getOilmeter() { return data.oilcounter; }

/**
 * *******************************************************************
 * @brief   Set new value for Oilcounter and safe to FLASH
 * @param   setvalue  new setvalue
 * @return  none
 * *******************************************************************/
void cmdSetOilmeter(long setvalue) {

  data.oilcounter = setvalue;
  cmdStoreOilmeter();

  char messageDe[96], messageEn[96];
  snprintf(messageDe, sizeof(messageDe), "Ölzähler wurde gesetzt auf: %ld = %.2f L", data.oilcounter, ((float)data.oilcounter) / 100.0);
  snprintf(messageEn, sizeof(messageEn), "oilcounter was set to: %ld = %.2f L", data.oilcounter, ((float)data.oilcounter) / 100.0);
  km271Feedback(messageDe, messageEn);

  sendOilmeter();
}

/**
 * *******************************************************************
 * @brief   store actual Oilcountervalue to FLASH
 * @param   none
 * @return  none
 * *******************************************************************/
void cmdStoreOilmeter() {

  nvs_handle_t nvs_handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Failed to open NVS");
    return;
  }

  nvs_set_i32(nvs_handle, "oilcounter", data.oilcounter);
  nvs_commit(nvs_handle);
  nvs_close(nvs_handle);
}

/**
 * *******************************************************************
 * @brief   load Oilcountervalue from FLASH
 * @param   none
 * @return  none
 * *******************************************************************/
void cmdLoadOilmeter() {
  nvs_handle_t nvs_handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Failed to open NVS");
    return;
  }

  err = nvs_get_i32(nvs_handle, "oilcounter", &data.oilcounter);

  if (err == ESP_ERR_NVS_NOT_FOUND) {
    // Try to read from EEPROM if not found in NVS (migration from an old
    // firmware). EEPROM.begin() has to be called first - without it the read
    // returns an uninitialised buffer, which was then committed to NVS as the
    // starting oil counter on every fresh device.
    EEPROM.begin(sizeof(data));
    EEPROM.get(0, data);
    EEPROM.end();

    // save to NVS for future use
    nvs_set_i32(nvs_handle, "oilcounter", data.oilcounter);
    nvs_commit(nvs_handle);
    ESP_LOGI(TAG, "Migrated oilcounter=%lu from EEPROM to NVS", data.oilcounter);
  }

  nvs_close(nvs_handle);
  return;
}

/**
 * *******************************************************************
 * @brief   Basic Setup for Oilcounter components
 * @param   none
 * @return  none
 * *******************************************************************/
void setupOilmeter() {

  cmdLoadOilmeter(); // load oilcounter from NVS
  ESP_LOGI(TAG, "restored value from Flash: %lu", data.oilcounter);

  // Require a stable open contact before accepting a complete close/open cycle.
  // Seed the debounce output as closed so an initially open contact also has
  // to pass the opening debounce time. A contact closed at boot is not counted.
  oilPulseState = OilPulseState::WaitForOpen;
  oilTrigger.delayOnOff(true, 0, 0);
}

/**
 * *******************************************************************
 * @brief   Cyclic Oilcounter function
 * @param   none
 * @return  none
 * *******************************************************************/
void cyclicOilmeter() {
  if (config.gpio.trigger_oilcounter == -1) {
    if (!errTriggerGpioNotSet) {
      ESP_LOGE(TAG, "trigger_oilcounter is not set");
      errTriggerGpioNotSet = true;
    }
    return;
  }
  if (config.oilmeter.pulse_per_liter == 0) {
    if (!errPulsePerLiterNotSet) {
      ESP_LOGE(TAG, "pulse_per_liter is not set");
      errPulsePerLiterNotSet = true;
    }
    return;
  }

  errTriggerGpioNotSet = false;
  errPulsePerLiterNotSet = false;

  // The Reed contact pulls the input low when the rocker moves forward.
  bool currentInput = !digitalRead(config.gpio.trigger_oilcounter);
  if (config.gpio.led_oilcounter != -1) {
    digitalWrite(config.gpio.led_oilcounter, !currentInput);
  }

  // Count on the debounced release, matching the mechanical counter's return
  // stroke. Both closing and opening must be stable for the configured time.
  byte trigger = oilTrigger.delayOnOffTrigger(currentInput, config.oilmeter.debounce_time, config.oilmeter.debounce_time);
  bool completedCycle = false;
  if (trigger == 0) {
    completedCycle = oilPulseState == OilPulseState::WaitForRelease;
    oilPulseState = OilPulseState::WaitForClose;
  } else if (trigger == 1 && oilPulseState == OilPulseState::WaitForClose) {
    oilPulseState = OilPulseState::WaitForRelease;
  }

  // Static accumulator for the fractional part (the remaining hundredths per liter)
  static int oil_remainder = 0;

  if (completedCycle) {
    // Objective: 1 liter = 100 hundredths, so each impulse should add (100 / pulse_per_liter) hundredths.
    // Since (100 / pulse_per_liter) may not be an integer,
    // we add the integer part directly and accumulate the remainder.
    int baseIncrement = 100 / config.oilmeter.pulse_per_liter;      // Integer part increment
    int remainderIncrement = 100 % config.oilmeter.pulse_per_liter; // Remainder to accumulate

    data.oilcounter += baseIncrement;
    oil_remainder += remainderIncrement;

    // When the accumulated remainder reaches or exceeds the threshold,
    // add one additional hundredth to the counter and subtract the threshold.
    if (oil_remainder >= config.oilmeter.pulse_per_liter) {
      data.oilcounter += 1;
      oil_remainder -= config.oilmeter.pulse_per_liter;
    }

    // Publish on every pulse. This used to sit inside the remainder branch
    // above, which never runs when pulse_per_liter divides 100 evenly (the
    // documented Braun HZ5 default of 50 gives a remainder of 0), so the live
    // value only ever updated once an hour from the cyclic timer below.
    sendOilmeter();

    // Persist roughly every 0.5 litre. This has to stay inside the pulse
    // branch: the counter is a level, not an edge, so at the top level it
    // stayed on a multiple of 50 between pulses - for months over summer - and
    // rewrote NVS on every single loop iteration.
    if ((data.oilcounter % 50) == 0) {
      cmdStoreOilmeter();
    }
  }

  // Send cyclic information periodically
  if (oilCyclicInfo.cycleTrigger(OILCYCLICINFO_TIME)) {
    sendOilmeter();
  }
}
