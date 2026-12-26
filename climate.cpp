#include "climate.h"
#include <WiFi.h>
#include "maintenance.h"
#include "model.h"
#include "services.h"
#include "tft_parallel.h"
#include "widgets.h"
#include <Fonts/FreeSansBold24pt7b.h>

namespace {
constexpr uint16_t WARM = rgb565(255, 179, 73);
constexpr uint16_t COOL = rgb565(87, 205, 252);
constexpr uint16_t MUTED = rgb565(190, 198, 214);
enum View { HOME, TEMP, HUMIDITY, TIMERS, DIAGNOSTICS };
View view;
bool weekly, holding;
uint32_t heldAt, lastDraw, drawnVersion;
int lastMinute, lastWiFi, lastLights, lastValues;
int selectedSlot = -1;
char lastTimer[48];

void timerLabel(char *buf, size_t size) {
  uint32_t remaining = timerSeconds();
  switch (timerState()) {
    case TimerState::Counting:
      snprintf(buf, size, "Off in %02u:%02u", (unsigned)(remaining / 60), (unsigned)(remaining % 60));
      break;
    case TimerState::Waiting: strlcpy(buf, "Connecting...", size); break;
    case TimerState::Sending: strlcpy(buf, "Switching off", size); break;
    case TimerState::Failed: strlcpy(buf, "Timer failed", size); break;
    case TimerState::Done: strlcpy(buf, "Timer done", size); break;
    default: strlcpy(buf, view == TIMERS ? "Select a duration" : "Set timer  >", size);
  }
}

void drawClock() {
  time_t now = hubTime();
  int minute = now / 60;
  if (lastMinute != minute) {
    lastMinute = minute;
    char date[32] = "Waiting for time", clock[12] = "--:--";
    if (now) {
      tm local{};
      localtime_r(&now, &local);
      strftime(date, sizeof date, "%a, %d %b", &local);
      strftime(clock, sizeof clock, "%H:%M", &local);
    }
    tft.fillRect(4, 0, 162, 86, C_BG);
    textIn(13, 1, 149, 24, date, F_REG, MUTED, 0);
    textIn(9, 25, 150, 58, clock, &FreeSansBold24pt7b, C_TEXT);
  }
  bool wifi = WiFi.status() == WL_CONNECTED;
  if (lastWiFi != wifi) {
    lastWiFi = wifi;
    tft.fillRect(173, 0, 147, 31, C_BG);
    textIn(174, 3, 107, 24, wifi ? "Wi-Fi" : "Offline", F_REG, wifi ? C_GREEN : C_RED, 2);
    for (int i = 0; i < 3; ++i)
      tft.fillRect(288 + i * 7, 17 - i * 5, 4, 6 + i * 5, wifi ? C_GREEN : C_RED);
  }
  char label[48];
  timerLabel(label, sizeof label);
  if (strcmp(label, lastTimer)) {
    strcpy(lastTimer, label);
    tft.fillRoundRect(170, 36, 141, 42, 10, C_CARD);
    textIn(170, 36, 141, 42, label, F_BOLD, timerState() == TimerState::Failed ? C_RED : C_ACCENT);
  }
}

void card(int x, bool temp) {
  uint16_t color = temp ? WARM : COOL;
  tft.fillRoundRect(x, 88, 147, 101, 12, C_CARD);
  int cx = x + 19;
  if (temp) {
    tft.fillRoundRect(cx - 4, 97, 9, 18, 4, color);
    tft.fillCircle(cx, 113, 6, color);
    tft.fillRect(cx - 1, 100, 3, 7, C_CARD);
  } else {
    tft.fillTriangle(cx, 97, cx - 7, 110, cx + 7, 110, color);
    tft.fillCircle(cx, 111, 7, color);
    tft.fillCircle(cx - 2, 113, 2, C_TEXT);
  }
  textIn(x + 33, 94, 111, 26, temp ? "Temperature" : "Humidity", F_REG, MUTED, 0);
}

void drawValue(int x, bool temp) {
  bool valid = sensorState == SensorState::Live;
  char digits[8] = "--";
  if (valid) snprintf(digits, sizeof digits, "%d", temp ? reading.c : reading.rh);
  int width = textWidth(digits, &FreeSansBold24pt7b);
  int left = x + (147 - width - 35) / 2;
  tft.fillRect(x + 4, 121, 139, 61, C_CARD);
  if (!valid) {
    textIn(x, 122, 147, 56, sensorState == SensorState::Failed ? "Retrying" : "Reading",
           F_BOLD, sensorState == SensorState::Failed ? WARM : MUTED);
    return;
  }
  textIn(left, 122, width, 58, digits, &FreeSansBold24pt7b, C_TEXT);
  int unit = left + width + 6;
  if (temp) tft.drawCircle(unit + 3, 143, 3, WARM);
  textIn(unit + (temp ? 10 : 0), 135, 25, 32, temp ? "C" : "%", F_TITLE, temp ? WARM : COOL, 0);
  Sample prior;
  uint32_t slot = hubTime() / SLOT_SECONDS;
  if (slot >= SLOTS_PER_HOUR && history.read(slot - SLOTS_PER_HOUR, prior)) {
    int change = temp ? reading.c - prior.c : reading.rh - prior.rh;
    int cx = x + 135;
    uint16_t color = temp ? WARM : COOL;
    if (change == 0) tft.drawFastHLine(cx - 4, 151, 9, MUTED);
    else {
      int dir = change > 0 ? -1 : 1;
      tft.fillTriangle(cx, 151 + dir * 7, cx - 5, 151, cx + 5, 151, color);
      tft.fillRect(cx - 1, dir < 0 ? 151 : 145, 3, 7, color);
    }
  }
}

void dashboard() {
  drawClock();
  int values = (int)sensorState * 100000 + (reading.c + 40) * 128 + reading.rh;
  if (lastValues != values || drawnVersion != history.version) {
    drawnVersion = history.version;
    lastValues = values;
    drawValue(9, true);
    drawValue(164, false);
  }
  Bulb bulbsNow[MAX_BULBS];
  int count = snapshot(bulbsNow), on = 0;
  for (int i = 0; i < count; ++i) on += bulbsNow[i].on;
  if (lastLights == count * 10 + on) return;
  lastLights = count * 10 + on;
  char buf[32] = "Open lighting";
  if (count) snprintf(buf, sizeof buf, "Lights     %d/%d on", on, count);
  tft.fillRoundRect(9, 196, 302, 39, 10, C_ACCENT);
  textIn(25, 196, 260, 39, buf, F_BOLD, C_BG);
  textIn(271, 196, 35, 39, ">", F_TITLE, C_BG);
}

void backButton() {
  textIn(0, 0, 72, 36, "< Back", F_BOLD, C_ACCENT);
}

void drawWeek(int32_t today, bool temp, uint16_t color) {
  const char *cols[] = {"Day", "Min", "Avg", "Max", "Reads"};
  const int centers[] = {45, 115, 170, 227, 285};
  for (int j = 0; j < 5; ++j) textIn(centers[j]-30, 38, 60, 22, cols[j], F_REG, MUTED);
  for (int i = 0; i < 7; ++i) {
    int32_t d = today - 1 - i;
    const Day *day = history.summary(d);
    int y = 62 + i * 25;
    if (i % 2 == 0) tft.fillRoundRect(5, y, 310, 24, 5, C_CARD);
    tm calendar{};
    time_t epoch = (time_t)d * 86400;
    gmtime_r(&epoch, &calendar);
    char buf[24];
    strftime(buf, sizeof buf, "%a %d", &calendar);
    textIn(8, y, 76, 24, buf, F_REG, C_TEXT);
    if (!day) {
      textIn(90, y, 220, 24, "No readings", F_REG, C_DIM);
      continue;
    }
    const Stats &s = temp ? day->temp : day->humidity;
    for (int j = 1; j < 5; ++j) {
      if (j == 2) snprintf(buf, sizeof buf, "%.1f", s.mean());
      else snprintf(buf, sizeof buf, "%d", j == 1 ? s.low : j == 3 ? s.high : (int)s.count);
      textIn(centers[j]-29, y, 58, 24, buf, F_REG, j == 2 ? color : C_TEXT);
    }
  }
}

void drawGraph(uint32_t last, bool temp, uint16_t color) {
  Stats stats;
  uint32_t first = last - GRAPH_SLOTS + 1;
  Sample value;
  for (uint32_t slot = first; slot <= last; ++slot)
    if (history.read(slot, value)) stats.add(temp ? value.c : value.rh);
  if (!stats.count) {
    textIn(0, 90, 320, 40, "Waiting for a reading", F_REG, MUTED);
    return;
  }
  int lo = stats.low, hi = stats.high;
  if (lo == hi) { --lo; ++hi; }
  char buf[48];
  for (int i = 0; i <= 2; ++i) {
    int y = 58 + 48 * i;
    tft.drawFastHLine(26, y, 288, C_CARDSEL);
    if (i != 1) {
      snprintf(buf, sizeof buf, "%d", i ? lo : hi);
      textIn(0, y-8, 22, 16, buf, nullptr, MUTED, 2);
    }
  }
  for (int i = 0; i <= 4; ++i) {
    int x = 26 + i * 287 / 4;
    tft.drawFastVLine(x, 58, 97, C_CARDSEL);
    textIn(x-18 - (i==4 ? 12 : 0), 159, 36, 18, i == 0 ? "-24h" : i == 1 ? "-18h" :
           i == 2 ? "-12h" : i == 3 ? "-6h" : "Now", nullptr, MUTED);
  }
  int prev = -1;
  for (int i = 0; i < GRAPH_SLOTS; ++i) {
    if (!history.read(first + i, value)) { prev = -1; continue; }
    int v = temp ? value.c : value.rh;
    int y = 154 - 96 * (v - lo) / (hi - lo);
    int x = 26 + i;
    if (prev >= 0) tft.drawLine(x-1, prev, x, y, color);
    tft.fillCircle(x, y, 1, color);
    prev = y;
  }
  snprintf(buf, sizeof buf, "Min %d    Avg %.1f    Max %d", stats.low, stats.mean(), stats.high);
  textIn(0, 180, 320, 28, buf, F_BOLD, color);
  if (selectedSlot >= 0) {
    uint32_t slot = first + selectedSlot;
    time_t stamp = (time_t)slot * SLOT_SECONDS;
    tm local{};
    localtime_r(&stamp, &local);
    char when[20];
    strftime(when, sizeof when, "%a %H:%M", &local);
    tft.drawFastVLine(26 + selectedSlot, 54, 105, C_TEXT);
    if (history.read(slot, value))
      snprintf(buf, sizeof buf, "%s    %d%s", when, temp ? value.c : value.rh, temp ? " C" : "%");
    else snprintf(buf, sizeof buf, "%s    No reading", when);
  } else snprintf(buf, sizeof buf, "%d / 288 samples  |  every 5 min", stats.count);
  textIn(0, 211, 320, 21, buf, F_REG, MUTED);
}

void drawHistory() {
  drawnVersion = history.version;
  bool temp = view == TEMP;
  uint16_t color = temp ? WARM : COOL;
  tft.fillScreen(C_BG);
  backButton();
  textIn(75, 0, 152, 36, temp ? "Temp. (C)" : "Humidity (%)", F_BOLD, color);
  tft.fillRoundRect(230, 2, 85, 33, 9, C_CARDSEL);
  textIn(230, 2, 85, 33, weekly ? "24 h >" : "7 days >", F_BOLD, C_TEXT);
  time_t now = hubTime();
  if (!now) textIn(0, 95, 320, 36, "Waiting for network time", F_REG, MUTED);
  else if (weekly) drawWeek(localDay(now), temp, color);
  else drawGraph(now / SLOT_SECONDS, temp, color);
}

void drawTimers(bool full) {
  if (full) {
    tft.fillScreen(C_BG);
    backButton();
    textIn(78, 0, 232, 36, "Turn all lights off", F_BOLD, C_TEXT);
    for (int i = 0; i < 4; ++i) {
      int x = 9 + (i % 2) * 155, y = 88 + (i / 2) * 51;
      char label[16];
      snprintf(label, sizeof label, "%d min", 15 * (i+1));
      tft.fillRoundRect(x, y, 147, 44, 9, C_CARD);
      textIn(x, y, 147, 44, label, F_BOLD, C_ACCENT);
    }
    tft.fillRoundRect(9, 193, 302, 41, 10, C_CARDSEL);
    textIn(9, 193, 302, 41, "Cancel timer", F_BOLD, C_TEXT);
  }
  char label[48];
  timerLabel(label, sizeof label);
  if (!full && !strcmp(lastTimer, label)) return;
  strcpy(lastTimer, label);
  tft.fillRect(0, 40, 320, 42, C_BG);
  textIn(0, 40, 320, 42, label, F_TITLE, timerState()==TimerState::Failed ? C_RED : COOL);
}
}  // namespace

void climateBegin() { servicesBegin(); }

void climateShow() {
  view = HOME;
  holding = false;
  lastMinute = lastWiFi = lastLights = lastValues = -1;
  lastTimer[0] = 0;
  if (millis() - sampleTime >= 2500) sensorState = SensorState::Starting;
  tft.fillScreen(C_BG);
  card(9, true);
  card(164, false);
  dashboard();
}

bool climatePress(int x, int y) {
  if (view == DIAGNOSTICS) {
    maintenanceTouch(x, y);
    if (maintenancePress(x, y)) climateShow();
  } else if (view == HOME) {
    if (x >= 244 && y < 35) {
      holding = true;
      heldAt = millis();
    } else if (y < 86) {
      view = TIMERS;
      drawTimers(true);
    } else if (y < 193) {
      view = x < 160 ? TEMP : HUMIDITY;
      selectedSlot = -1;
      weekly = false;
      drawHistory();
    } else return true;
  } else if (x < 80 && y < 40) {
    climateShow();
  } else if (view == TIMERS) {
    if (y >= 193) cancelTimer();
    else if (y >= 88 && y < 183 && (y - 88) % 51 < 44)
      startTimer(15 * (1 + (x >= 160) + 2 * ((y - 88) / 51)));
    drawTimers(false);
  } else if (x >= 225 && y < 40) {
    weekly = !weekly;
    selectedSlot = -1;
    drawHistory();
  } else if (!weekly && y >= 48 && y < 176) {
    selectedSlot = constrain(x - 26, 0, GRAPH_SLOTS - 1);
    drawHistory();
  }
  return false;
}

void climateHold(int x, int y) {
  if (view == DIAGNOSTICS) maintenanceTouch(x, y);
  if (!holding) return;
  if (x < 236 || y > 44) { climateRelease(); return; }
  uint32_t ms = millis() - heldAt;
  if (ms >= 5000) {
    holding = false;
    view = DIAGNOSTICS;
    maintenanceTouch(x, y);
    maintenanceShow();
  } else tft.drawFastHLine(242, 31, 68 * ms / 5000 + 1, C_ACCENT);
}

void climateRelease() {
  if (holding) tft.drawFastHLine(242, 31, 70, C_BG);
  holding = false;
}

void climateUpdate() {
  servicesTick(view == HOME || view == DIAGNOSTICS, false);
  if (view == DIAGNOSTICS) { maintenanceUpdate(); return; }
  if (millis() - lastDraw < 200) return;
  lastDraw = millis();
  if (view == HOME) dashboard();
  else if (view == TIMERS) drawTimers(false);
  else if (drawnVersion != history.version) drawHistory();
}
