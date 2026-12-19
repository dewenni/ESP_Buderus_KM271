#pragma once

#include <stdint.h>

// One shared minute sample: boiler, hot water, solar, HC1, HC2, outside.
// Temperatures use the original KM271 bytes. Validity bits 0..5 mark
// temperature pairs and 6..11 mark the six operating states.
struct DashboardSample {
  uint32_t time; // monotonic seconds since boot, independent of NTP adjustments
  uint8_t temperatures[12];
  uint16_t valid;
  uint8_t states; // burner, priority, HC1 pump, HC2 pump, charging, circulation
};
static_assert(sizeof(DashboardSample) == 20, "Keep the history sample compact");

class DashboardHistoryBuffer {
public:
  static constexpr uint32_t RetentionSeconds = 6 * 3600;
  static constexpr uint32_t Capacity = RetentionSeconds / 60 + 1;
  void append(const DashboardSample &sample) {
    rows[latest % Capacity] = sample;
    ++latest;
    if (count < Capacity) ++count;
  }
  uint32_t end() const { return latest; }
  const DashboardSample *get(uint32_t sequence) const {
    return sequence && sequence <= latest && latest - sequence < count ? &rows[(sequence - 1) % Capacity] : nullptr;
  }
  uint32_t first(uint32_t now, uint32_t seconds) const {
    uint32_t sequence = latest - count + 1;
    while (sequence <= latest && now - get(sequence)->time > seconds) ++sequence;
    return sequence;
  }

private:
  DashboardSample rows[Capacity]{};
  uint32_t latest = 0;
  uint32_t count = 0;
};

void dashboardHistoryCyclic();
void dashboardHistoryReply(uint32_t clientId, const char *request);
