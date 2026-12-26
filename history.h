#pragma once
#include <stdint.h>
#include <time.h>

// Epoch slots keep the graph continuous across midnight and time changes.
constexpr int SLOTS_PER_HOUR = 12;
constexpr int GRAPH_SLOTS = SLOTS_PER_HOUR * 24;
constexpr int SLOT_SECONDS = 3600 / SLOTS_PER_HOUR;
struct Sample { int8_t c; uint8_t rh; };
struct Stats {
  uint16_t count = 0;
  int32_t sum = 0;
  int low = 0, high = 0;
  void add(int value);
  float mean() const { return count ? (float)sum / count : 0; }
};
struct Day {
  int32_t date = 0;  // local calendar day number
  Stats temp, humidity;
};
int32_t localDay(time_t epoch);

class History {
 public:
  void begin();
  void advance(uint32_t slot);
  void record(uint32_t slot, Sample value);
  bool read(uint32_t slot, Sample &value) const;
  const Day *summary(int32_t date) const;
  bool saved() const { return storageOK; }
  uint32_t version = 0;
 private:
  // Keep a little more than a day to cover partial hours and 25-hour days.
  struct Hour {
    uint32_t hour;
    uint16_t valid;
    Sample samples[SLOTS_PER_HOUR];
  };
  static constexpr int HOURS = 26;
  Hour hours[HOURS]{};
  Day days[7]{};
  uint32_t latest = 0, checked = 0;
  bool storageOK = false;
};
extern History history;
