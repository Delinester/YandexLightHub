// Run from the project root with bash tests/run.sh
#include "history.h"
#include <Preferences.h>
#include <cassert>
#include <cstdlib>
#include <cmath>

int main() {
  setenv("TZ", "UZT-5", 1);
  tzset();
  // 2024-02-28 at midnight in Tashkent, just before leap day.
  time_t epoch = 1709078400 - 5 * 3600;
  const uint32_t start = epoch / SLOT_SECONDS;
  const int day = localDay(epoch);
  assert(day == 19781 && localDay(epoch - 1) == day - 1);
  History log;
  log.begin();
  assert(log.saved());
  for (unsigned d = 0; d < 9; ++d) {
    for (unsigned i = 0; i < GRAPH_SLOTS; ++i) {
      auto slot = start + d * GRAPH_SLOTS + i;
      if (d == 6 && i == 12) continue;  // failed sensor
      log.record(slot, {(int8_t)(i % 2 ? 30 : 20), (uint8_t)(40 + d)});
      log.record(slot, {45, 98});        // duplicate
    }
    // Day 8 ends during a simulated power cut.
    if (d != 8) log.advance(start + (d + 1) * GRAPH_SLOTS);
  }
  History restored;
  restored.begin();
  restored.advance(start + 9 * GRAPH_SLOTS);
  assert(!restored.summary(day + 1));
  for (int d = 2; d < 9; ++d) {
    const Day *entry = restored.summary(day + d);
    assert(entry && entry->temp.count == (d == 6 ? 287 : 288));
    assert(entry->humidity.mean() == 40 + d);
    assert(entry->temp.low == 20 && entry->temp.high == 30);
    if (d != 6) assert(entry->temp.mean() == 25);
    else assert(fabs(entry->temp.mean() - 7180.0/287) < 0.001);
  }
  Sample sample;
  for (int i = 0; i < GRAPH_SLOTS; ++i) {
    assert(restored.read(start + 8 * GRAPH_SLOTS + i, sample));
    assert(sample.rh == 48);
  }
  assert(!restored.read(start, sample));
  assert(Preferences::data.size() == 27);
  History afterMidnight;
  afterMidnight.begin();
  assert(afterMidnight.summary(day+8));
  afterMidnight.advance(start + 12 * GRAPH_SLOTS);
  assert(!afterMidnight.summary(day+10));
  Preferences::fail = true;
  afterMidnight.record(start + 12 * GRAPH_SLOTS, {22, 80});
  assert(!afterMidnight.saved());
  assert(afterMidnight.read(start + 12 * GRAPH_SLOTS, sample) && sample.rh == 80);
  puts("Daily and weekly summaries, flash restore, missing data and ring rollover passed.");
}
