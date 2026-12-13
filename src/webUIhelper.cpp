#include <language.h>
#include <message.h>
#include <webUI.h>
#include <webUIhelper.h>

/**
 * *******************************************************************
 * @brief   create ON/OFF String from integer
 * @param   value as integer
 * @return  pointer to char array - pay attention, it is local static
 * *******************************************************************/
const char *onOffString(uint8_t value) {
  static char ret_str[64];
  if (value != 0)
    snprintf(ret_str, sizeof(ret_str), "%s", WEB_TXT::ON[config.lang]);
  else
    snprintf(ret_str, sizeof(ret_str), "%s", WEB_TXT::OFF[config.lang]);

  return ret_str;
}
/**
 * *******************************************************************
 * @brief   create ERROR/OK String from integer
 * @param   value as integer
 * @return  pointer to char array - pay attention, it is local static
 * *******************************************************************/
const char *errOkString(uint8_t value) {
  static char ret_str[64];
  if (value != 0)
    snprintf(ret_str, sizeof(ret_str), "%s", WEB_TXT::ERROR[config.lang]);
  else
    snprintf(ret_str, sizeof(ret_str), "%s", WEB_TXT::OK[config.lang]);

  return ret_str;
}

// The selected source remains shared across browsers, as in the previous logger.
static e_logTyp logType = SYSLOG;

void webClearLog() { clearLogBuffer(logType); }

void webSetLogType(e_logTyp typ) {
  logType = typ;
  webUI.wsUpdateWebValue("p10_logger_type", static_cast<long>(logType));
}

void webUpdateLog() { webUI.wsNotifyLogChanged(logRevision(logType), config.log.order); }

// Called on the loop task, with one small batch per browser request.
void webReadLogBatch(uint32_t clientId, const char *value) {
  JsonDocument request;
  if (deserializeJson(request, value) || !request["request"].is<uint32_t>() ||
      (!request["cursor"].isNull() && !request["cursor"].is<uint32_t>())) return;
  LogBatch batch;
  readLogBatch(logType, request["cursor"].isNull(), request["cursor"] | 0U, batch);
  JsonDocument reply;
  reply["type"] = "loggerEntries";
  reply["request"] = request["request"].as<uint32_t>();
  reply["cursor"] = batch.cursor;
  reply["reset"] = batch.reset;
  reply["more"] = batch.more;
  reply["order"] = config.log.order;
  reply["limit"] = MAX_LOG_LINES;
  reply["source"] = static_cast<uint8_t>(logType);
  JsonArray entries = reply["entries"].to<JsonArray>();
  for (uint8_t i = 0; i < batch.count; ++i) entries.add(batch.entries[i]);
  webUI.wsSendClient(clientId, reply);
}
