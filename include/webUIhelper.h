#pragma once
#include <stdint.h>

/* P R O T O T Y P E S ********************************************************/
const char *onOffString(uint8_t value);
const char *errOkString(uint8_t value);
void webReadLogBatch(uint32_t clientId, const char *value);
void webUpdateLog();
void webSetLogType(e_logTyp typ);
void webClearLog();