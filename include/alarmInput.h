#pragma once
#include <stdint.h>

enum class AlarmState : int8_t { Disabled = -3, Invalid = -2, Pending = -1, Clear = 0, Active = 1 };

void setupAlarmInput(bool pinInUse);
void cyclicAlarmInput();
void publishAlarmInput();
AlarmState alarmInputState();
const char *alarmInputName(uint8_t language);
const char *alarmInputSince();
int alarmInputPin();
bool alarmInputActiveLow();
