#include <Arduino.h>
#include <DHT.h>
#include <WiFi.h>
#include <esp_timer.h>
#include <esp_sntp.h>
#include <atomic>
#include "config.h"
#include "pins.h"
#include "services.h"

static DHT sensor(TEMPERATURE_PIN, DHT11);
SensorState sensorState = SensorState::Starting;
Sample reading{};
uint32_t sampleTime;
static std::atomic<TimerState> timer{TimerState::Idle};
static int64_t deadline;
static std::atomic<uint32_t> lastSync{0};
static bool needClockRadio;
static uint32_t nextAttempt, radioUntil;
static bool online;
static constexpr uint32_t RESYNC_S = 6 * 3600;

// With no wall clock after a cold boot, remember the uptime of each sample.
// Assign calendar dates only after the first sync, in chronological order.
struct PendingSample { uint32_t up; Sample value; };
static PendingSample pending[GRAPH_SLOTS];
static unsigned head, queued;
static uint32_t nextCapture;

static void bufferReading(uint32_t up) {
  if (queued == GRAPH_SLOTS) {
    head = (head + 1) % GRAPH_SLOTS;
    --queued;
  }
  pending[(head + queued++) % GRAPH_SLOTS] = {up, reading};
  nextCapture = up + SLOT_SECONDS;
}

static void restoreBuffered(time_t now, uint32_t up) {
  // Bound flash writes per iteration so touch and motion remain responsive.
  for (int i = 0; i < 4 && queued; ++i) {
    const PendingSample &p = pending[head];
    uint32_t age = up - p.up;
    if (age < 86400) history.record((now - age) / SLOT_SECONDS, p.value);
    head = (head + 1) % GRAPH_SLOTS;
    --queued;
  }
}

uint32_t uptimeSeconds() { return esp_timer_get_time() / 1000000; }
bool clockSynced() { return lastSync.load() != 0; }
time_t hubTime() {
  time_t now = time(nullptr);
  return now >= 1704067200 ? now : 0;  // exclude the initial 1970 clock
}

TimerState timerState() { return timer.load(); }
void startTimer(unsigned minutes) {
  if (timerState() == TimerState::Sending || timerState() == TimerState::Waiting) return;
  deadline = esp_timer_get_time() + minutes * 60000000LL;
  timer.store(TimerState::Counting);
}
uint32_t timerSeconds() {
  if (timerState() != TimerState::Counting) return 0;
  int64_t left = deadline - esp_timer_get_time();
  return left > 0 ? (left + 999999) / 1000000 : 0;
}
bool cancelTimer() {
  TimerState current = timerState();
  return current != TimerState::Sending && timer.compare_exchange_strong(current, TimerState::Idle);
}
bool timerClaim() {
  TimerState expected = TimerState::Waiting;
  return timer.compare_exchange_strong(expected, TimerState::Sending);
}
void timerComplete(bool ok) { timer.store(ok ? TimerState::Done : TimerState::Failed); }

bool servicesNeedRadio() {
  TimerState state = timerState();
  return needClockRadio || state == TimerState::Waiting || state == TimerState::Sending;
}

void servicesBegin() {
  setenv("TZ", HUB_TIMEZONE, 1);
  tzset();
  esp_sntp_set_time_sync_notification_cb([](timeval *) {
    lastSync.store(uptimeSeconds() + 1);
  });
  sensor.begin();
  history.begin();
  sampleTime = millis();
}

static void serviceClock(bool standby) {
  uint32_t up = uptimeSeconds();
  uint32_t synced = lastSync.load();
  bool due = !synced || up + 1 - synced >= RESYNC_S;
  if (!standby || !due || up >= radioUntil) needClockRadio = false;
  if (standby && due && up >= nextAttempt) {
    // Retry even if nobody walks past the sleeping hub. Bound the radio time.
    needClockRadio = true;
    radioUntil = up + 30;
    nextAttempt = up + 900;
  }
  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !online && due)
    configTzTime(HUB_TIMEZONE, HUB_NTP_1, HUB_NTP_2);
  online = connected;
}

void servicesTick(bool dashboard, bool standby) {
  if (timerState() == TimerState::Counting && timerSeconds() == 0)
    timer.store(TimerState::Waiting);
  // Never replay an expired lights-off request hours after an outage.
  if (timerState() == TimerState::Waiting && esp_timer_get_time() - deadline >= 120000000LL) {
    TimerState expected = TimerState::Waiting;
    timer.compare_exchange_strong(expected, TimerState::Failed);
  }
  static uint32_t lastPoll;
  uint32_t ms = millis();
  if (ms - lastPoll < 200) return;
  lastPoll = ms;
  serviceClock(standby);
  time_t now = hubTime();
  uint32_t up = uptimeSeconds();
  if (now && queued) {
    restoreBuffered(now, up);
    if (queued) return;
  }
  uint32_t slot = now / SLOT_SECONDS;
  history.advance(slot);
  Sample previous;
  bool missing = slot ? !history.read(slot, previous) : up >= nextCapture;
  // Off-screen the DHT is only needed for logging and retrying lost samples.
  if (ms - sampleTime < 2500 || (!dashboard && !missing)) return;
  sampleTime = ms;
  float c = sensor.readTemperature();
  float rh = sensor.readHumidity();
  if (!isfinite(c) || !isfinite(rh) || c < -40 || c > 80 || rh < 0 || rh > 100) {
    sensorState = SensorState::Failed;
    return;
  }
  sensorState = SensorState::Live;
  reading = {(int8_t)lroundf(c), (uint8_t)lroundf(rh)};
  if (missing) {
    if (slot) history.record(slot, reading);
    else bufferReading(up);
  }
}
