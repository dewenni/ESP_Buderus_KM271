#pragma once
#include <Arduino.h>

/* D E C L A R A T I O N S ****************************************************/
enum e_kmMsgTyp {
  KM_TYP_STATUS,    // Status value
  KM_TYP_CONFIG,    // Config Value
  KM_TYP_SENSOR,    // Sensor Value
  KM_TYP_ALARM,     // Alarm Message
  KM_TYP_INFO,      // Info Message
  KM_TYP_KM_DEBUG,  // KM271-Info Message
};

enum e_logTyp {
  SYSLOG,
  KMLOG,
};

#define MAX_LOG_LINES 150 // max log lines
#define MAX_LOG_ENTRY 100 // scratch space for incoming system log fragments

// Preserve the original 74 bytes of message text plus the terminator.
constexpr size_t LOG_TEXT_SIZE = 75;
constexpr size_t LOG_PREFIX_LENGTH = sizeof("DD.MM HH:MM:SS  ") - 1;
struct LogEntry {
  uint32_t timestamp;
  char text[LOG_TEXT_SIZE];
};
static_assert(sizeof(LogEntry) <= 80, "Check RAM budget for both log buffers");

struct s_logdata {
  int lastLine;
  uint16_t count;
  uint32_t revision;
  uint32_t edits; // In-place changes do not advance the row cursor.
  LogEntry buffer[MAX_LOG_LINES];
};


/* P R O T O T Y P E S ********************************************************/
void addPushoverMsg(const char *str);
void messageSetup();
void messageCyclic();
void km271Msg(e_kmMsgTyp typ, const char *desc, const char *value);
void km271Feedback(const char *de, const char *en);
inline void km271Feedback(const char *const text[]) { km271Feedback(text[0], text[1]); }
void km271Alarm(uint8_t index, const char *const labels[], const char *value, bool active);
void addLogBuffer(e_logTyp typ, const char *message);
void clearLogBuffer(e_logTyp typ);
void pauseKmLog();
void logKmFrame(const char *direction, const uint8_t *data, size_t length);
s_logdata *getLogBuffer(e_logTyp typ);
// Small, chronological copies; never send WebSocket data from the log callback.
constexpr uint8_t LOG_BATCH_LINES = 8;
struct LogBatch {
  char entries[LOG_BATCH_LINES][LOG_PREFIX_LENGTH + LOG_TEXT_SIZE];
  uint32_t cursor;
  uint8_t count;
  uint8_t replace;
  bool reset;
  bool more;
};
uint32_t logRevision(e_logTyp typ);
void readLogBatch(e_logTyp typ, bool full, uint32_t cursor, LogBatch &batch);
void setLogRecording(bool enabled);
void setLogLevel(uint8_t level);
