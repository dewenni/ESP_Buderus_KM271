#pragma once

#include <Arduino.h>

/* D E C L A R A T I O N S ********************************************************/
enum e_gpioOutput {
  GPIO_OUT_32 = 0,
  GPIO_OUT_33,
  GPIO_OUT_COUNT
};

/* P R O T O T Y P E S ********************************************************/
void setupGpioOutputs();
bool getGpioOutputState(e_gpioOutput output);
void setGpioOutputState(e_gpioOutput output, bool state);

bool parseGpioOutputPayload(const char *payload, size_t len, bool &state);
const char *gpioOutputCommandTopic(e_gpioOutput output, int lang);
const char *gpioOutputStatusTopic(e_gpioOutput output, int lang);
bool isGpioOutputCommandTopic(const char *topic, e_gpioOutput output);

void publishGpioOutputStatus(e_gpioOutput output);
void publishAllGpioOutputStatus();
