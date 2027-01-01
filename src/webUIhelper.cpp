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

// The cursor's high bit identifies the source. EspWebUI skips allocation when
// no client is connected. Only notify it about sources that actually changed.
void webUpdateLog(bool force) {
  static uint32_t lastSystem, lastKm;
  static int8_t lastLevel, lastMode, lastOrder, lastKmOrder;
  const uint32_t system = logRevision(SYSLOG), km = logRevision(KMLOG);
  const int level = config.log.system ? config.log.level : 0;
  const int mode = config.log.enable ? config.log.filter : -1;
  if (force || level != lastLevel) webUI.wsUpdateWebText("cfg_logger_level", long(level), true);
  if (force || mode != lastMode) {
    // Keep the raw-only toolbar in sync when a different client changes mode.
    JsonDocument notice;
    notice["type"] = "kmLogMode";
    notice["mode"] = mode;
    webUI.wsUpdateWebJSON(notice);
  }
  if (force || system != lastSystem || config.log.order != lastOrder)
    webUI.wsNotifyLogChanged(system, config.log.order);
  if (force || km != lastKm || config.log.km_order != lastKmOrder)
    webUI.wsNotifyLogChanged(km, config.log.km_order);
  lastLevel = level;
  lastMode = mode;
  lastSystem = system;
  lastKm = km;
  lastOrder = config.log.order;
  lastKmOrder = config.log.km_order;
}

// Called on the loop task, with one small batch per browser request.
void webReadLogBatch(uint32_t clientId, const char *value) {
  JsonDocument request;
  if (deserializeJson(request, value) || !request["request"].is<uint32_t>() ||
      (!request["cursor"].isNull() && !request["cursor"].is<uint32_t>())) return;
  if (!request["source"].is<uint8_t>() || request["source"].as<uint8_t>() > KMLOG) return;
  const e_logTyp logType = request["source"].as<uint8_t>() == KMLOG ? KMLOG : SYSLOG;
  LogBatch batch;
  readLogBatch(logType, request["cursor"].isNull(), request["cursor"] | 0U, batch);
  JsonDocument reply;
  reply["type"] = "loggerEntries";
  reply["request"] = request["request"].as<uint32_t>();
  reply["cursor"] = batch.cursor;
  reply["reset"] = batch.reset;
  if (batch.replace) reply["replace"] = batch.replace;
  reply["more"] = batch.more;
  reply["order"] = logType == KMLOG ? config.log.km_order : config.log.order;
  reply["limit"] = MAX_LOG_LINES;
  reply["source"] = static_cast<uint8_t>(logType);
  JsonArray entries = reply["entries"].to<JsonArray>();
  for (uint8_t i = 0; i < batch.count; ++i) entries.add(batch.entries[i]);
  webUI.wsSendClient(clientId, reply);
}
