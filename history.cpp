#include "history.h"
#include <Preferences.h>

History history;
static Preferences store;

void Stats::add(int v) {
  if (!count || v < low) low = v;
  if (!count || v > high) high = v;
  ++count;
  sum += v;
}

int32_t localDay(time_t epoch) {
  tm t{};
  localtime_r(&epoch, &t);
  int y = 1900 + t.tm_year - 1;
  return (y - 1969) * 365 + y / 4 - y / 100 + y / 400 - 477 + t.tm_yday;
}

void History::begin() {
  storageOK = store.begin("climate1", false);
  if (!storageOK) return;
  if (store.isKey("week") && store.getBytes("week", days, sizeof days) != sizeof days)
    storageOK = false;
  for (int i = 0; i < HOURS; ++i) {
    char key[8];
    snprintf(key, sizeof key, "h%d", i);
    if (!store.isKey(key)) continue;
    Hour &h = hours[i];
    if (store.getBytes(key, &h, sizeof h) != sizeof h || h.hour % HOURS != (unsigned)i) {
      h = {};
      storageOK = false;
      continue;
    }
    for (int j = 0; j < SLOTS_PER_HOUR; ++j) {
      uint32_t slot = h.hour * SLOTS_PER_HOUR + j;
      if ((h.valid & (1 << j)) && slot > latest) latest = slot;
    }
  }
}

bool History::read(uint32_t slot, Sample &value) const {
  uint32_t hour = slot / SLOTS_PER_HOUR;
  const Hour &h = hours[hour % HOURS];
  int j = slot % SLOTS_PER_HOUR;
  if (h.hour != hour || !(h.valid & (1 << j))) return false;
  value = h.samples[j];
  return true;
}

const Day *History::summary(int32_t date) const {
  if (date <= 0) return nullptr;
  const Day &d = days[date % 7];
  return d.date == date ? &d : nullptr;
}

// Finalize before reusing any hour. Also runs when midnight or power loss
// interrupts sampling. A day without a valid reading remains a gap.
void History::advance(uint32_t slot) {
  if (!slot || slot == checked) return;
  checked = slot;
  ++version;
  if (!latest || slot <= latest) return;
  int32_t date = localDay((time_t)latest * SLOT_SECONDS);
  if (date <= 0 || date >= localDay((time_t)slot * SLOT_SECONDS) || summary(date)) return;
  Day &day = days[date % 7];
  day = {};
  day.date = date;
  for (uint32_t s = latest; s && latest - s < HOURS * SLOTS_PER_HOUR; --s) {
    if (localDay((time_t)s * SLOT_SECONDS) != date) break;
    Sample value;
    if (!read(s, value)) continue;
    day.temp.add(value.c);
    day.humidity.add(value.rh);
  }
  if (store.putBytes("week", days, sizeof days) != sizeof days) storageOK = false;
}

void History::record(uint32_t slot, Sample value) {
  if (!slot || slot <= latest) return;
  advance(slot);
  uint32_t hour = slot / SLOTS_PER_HOUR;
  int i = hour % HOURS, j = slot % SLOTS_PER_HOUR;
  Hour &h = hours[i];
  if (h.hour != hour) { h = {}; h.hour = hour; }
  h.samples[j] = value;
  h.valid |= 1 << j;
  latest = slot;
  ++version;
  // Only rewrite the current hour, never the whole 24-hour array.
  char key[8];
  snprintf(key, sizeof key, "h%d", i);
  if (store.putBytes(key, &h, sizeof h) != sizeof h) storageOK = false;
}
