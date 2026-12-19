#include <dashboardHistory.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <km271.h>
#include <string.h>
#include <webUI.h>

static DashboardHistoryBuffer history;
static uint32_t lastSample = 0;
static bool started = false;

static uint32_t historySeconds() { return esp_timer_get_time() / 1000000ULL; }

static int sampleTemperature(const DashboardSample &sample, uint8_t channel) {
  const int value = sample.temperatures[channel];
  const bool signedTemperature = channel == 5 || channel >= 10;
  return (signedTemperature && value >= 128 ? value - 256 : value) * 10;
}

static void addTemperatureBounds(JsonArray bounds, uint32_t first, uint32_t end) {
  int minimum[6], maximum[6];
  for (uint8_t group = 0; group < 6; ++group) {
    minimum[group] = INT16_MAX;
    maximum[group] = INT16_MIN;
  }
  for (uint32_t cursor = first; cursor <= end; ++cursor) {
    const DashboardSample *sample = history.get(cursor);
    if (!sample) return;
    for (uint8_t group = 0; group < 6; ++group) {
      if (!(sample->valid & (1U << group))) continue;
      for (uint8_t channel = 2 * group; channel < 2 * group + 2; ++channel) {
        const int temperature = sampleTemperature(*sample, channel);
        if (temperature < minimum[group]) minimum[group] = temperature;
        if (temperature > maximum[group]) maximum[group] = temperature;
      }
    }
  }
  for (uint8_t group = 0; group < 6; ++group) {
    if (minimum[group] == INT16_MAX) {
      bounds.add(nullptr);
      bounds.add(nullptr);
    } else {
      bounds.add(minimum[group]);
      bounds.add(maximum[group]);
    }
  }
}

// Called on the loop task, including when no browser is connected.
void dashboardHistoryCyclic() {
  const uint32_t now = historySeconds();
  const uint16_t valid = km271ChartValidity();
  if (!started && !valid) return; // Never turn the zero-initialized status into measurements.
  if (started && now - lastSample < 60) return;
  const auto &status = *km271GetStatusValueAdr();
  DashboardSample sample{};
  sample.time = now;
  sample.valid = valid;
  const uint8_t values[] = {
      status.BoilerForwardTargetTemp, status.BoilerForwardActualTemp,
      status.HotWaterTargetTemp, status.HotWaterActualTemp,
      status.SolarWW, static_cast<uint8_t>(status.SolarCollector),
      status.HC1_HeatingForwardTargetTemp, status.HC1_HeatingForwardActualTemp,
      status.HC2_HeatingForwardTargetTemp, status.HC2_HeatingForwardActualTemp,
      static_cast<uint8_t>(status.OutsideTemp), static_cast<uint8_t>(status.OutsideDampedTemp)};
  for (uint8_t i = 0; i < 12; ++i) sample.temperatures[i] = values[i];
  sample.states = (status.BurnerStates != 0 ? 1 : 0) | ((status.HC1_OperatingStates_1 & (1U << 3)) ? 2 : 0) |
                  (status.HC1_PumpPower ? 4 : 0) | (status.HC2_PumpPower ? 8 : 0) |
                  ((status.HotWaterPumpStates & 3U) << 4);
  history.append(sample);
  lastSample = now;
  started = true;
}

// Reuse ArduinoJson and EspWebUI's WebSocket serialization. Only four samples
// are expanded to JSON at once; the fixed ring is never copied per client.
void dashboardHistoryReply(uint32_t clientId, const char *request) {
  unsigned long requestId, cursor, limit, seconds = 3600;
  bool backwards = false;
  int parsed = 0;
  if (!request) return;
  int fields = sscanf(request, "%lu:%lu:%lu%n", &requestId, &cursor, &limit, &parsed);
  if (fields != 3 || requestId > UINT32_MAX || cursor > UINT32_MAX || limit > UINT32_MAX) return;
  if (request[parsed]) {
    int rangeLength = 0;
    if (sscanf(request + parsed, ":%lu%n", &seconds, &rangeLength) != 1 ||
        (seconds != 3600 && seconds != DashboardHistoryBuffer::RetentionSeconds)) return;
    const char *suffix = request + parsed + rangeLength;
    backwards = strcmp(suffix, ":back") == 0;
    if (*suffix && !backwards) return;
  }
  const uint32_t now = historySeconds();
  const uint32_t first = history.first(now, seconds), latest = history.end();
  constexpr uint32_t pageSize = 4;
  uint32_t oldest = first, snapshotEnd = latest, pageFirst, pageEnd, next;
  bool reset;
  if (backwards) {
    // The cursor excludes the oldest row the browser already has. Limit is
    // zero for the first page, then the oldest sequence of this snapshot.
    reset = !limit;
    if (limit > oldest) oldest = limit;
    pageEnd = cursor && cursor <= latest ? cursor - 1 : latest;
    pageFirst = pageEnd >= pageSize ? pageEnd - pageSize + 1 : 1;
    if (pageFirst < oldest) pageFirst = oldest;
    next = pageFirst > oldest ? pageFirst : 0;
  } else {
    reset = !cursor || cursor < first || cursor > latest + 1 || (limit && (limit > latest || limit < cursor));
    if (limit && !reset) snapshotEnd = limit;
    pageFirst = reset ? first : cursor;
    pageEnd = pageFirst <= snapshotEnd && snapshotEnd - pageFirst >= pageSize ?
      pageFirst + pageSize - 1 : snapshotEnd;
    next = pageEnd < snapshotEnd ? pageEnd + 1 : 0;
  }
  static const uint32_t boot = esp_random();
  JsonDocument doc;
  doc["type"] = "dashboardHistory";
  doc["request"] = requestId;
  doc["boot"] = boot;
  doc["reset"] = reset;
  doc["now"] = now;
  doc["end"] = snapshotEnd;
  if (backwards) doc["first"] = oldest;
  const uint32_t elapsed = now - lastSample;
  doc["nextIn"] = snapshotEnd < latest ? 1 : !started ? 5 : elapsed < 60 ? 60 - elapsed : 1;
  // Send the snapshot's scales with its first page, before drawing any curves.
  if (reset) addTemperatureBounds(doc["bounds"].to<JsonArray>(), first, snapshotEnd);
  JsonArray rows = doc["rows"].to<JsonArray>();
  for (uint32_t current = pageFirst; current <= pageEnd; ++current) {
    const DashboardSample *sample = history.get(current);
    if (!sample) return; // A retry starts a fresh snapshot if the ring was overwritten.
    JsonArray row = rows.add<JsonArray>();
    row.add(sample->time);
    row.add(sample->valid);
    row.add(sample->states);
    for (uint8_t i = 0; i < 12; ++i) row.add(sampleTemperature(*sample, i));
  }
  doc["next"] = next;
  webUI.wsSendClient(clientId, doc);
}
