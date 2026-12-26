#include "Arduino.h"
#include "services.h"
#include <DHT.h>
#include <WiFi.h>
#include <esp_sntp.h>
#include <cassert>
#include <cstdio>

static time_t base;
extern "C" time_t __wrap_time(time_t *) { return base + ms / 1000; }

int main() {
  servicesBegin();
  assert(!clockSynced() && !hubTime());
  ms = 3000;
  servicesTick(false, true);
  assert(servicesNeedRadio() && sensorState == SensorState::Live);
  ms += 31000;
  servicesTick(false, true);
  assert(!servicesNeedRadio());
  // More than one day of offline readings, starting with a cold boot.
  for (int i = 1; i <= 290; ++i) {
    ms = i * 300000ULL + 3000;
    temperature = i % 2 ? 21 : 23;
    servicesTick(false, true);
  }
  WiFi.online = true;
  ms += 300;
  servicesTick(true, false);
  assert(configs == 1);
  base = 1709078400 - 5 * 3600;
  onSync(nullptr);
  for (int i = 0; i < 80; ++i) { ms += 250; servicesTick(false, true); }
  assert(clockSynced() && !servicesNeedRadio());
  uint32_t slot = hubTime()/SLOT_SECONDS;
  Sample s;
  for (int i = 0; i < GRAPH_SLOTS; ++i) {
    assert(history.read(slot-i, s));
    assert(s.c == (i%2 ? 21 : 23) && s.rh == 56);
  }
  assert(!history.read(slot - GRAPH_SLOTS, s));
  auto *yesterday = history.summary(localDay(base));
  assert(yesterday && yesterday->temp.count == 285);
  ms += 300000;
  temperature = NAN;
  servicesTick(false, true);
  assert(sensorState == SensorState::Failed && !history.read(slot+1, s));
  ms += 3000;
  temperature = 27;
  servicesTick(false, true);
  assert(history.read(slot+1, s) && s.c == 27);
  ms += 2600;
  temperature = 26;
  servicesTick(true, false);
  assert(reading.c == 26 && history.read(slot+1, s) && s.c == 27);
  // Timer deadlines ignore wall-clock corrections and 32-bit millis rollover.
  ms = UINT32_MAX - 3000;
  startTimer(15);
  assert(timerSeconds() == 900);
  base += 3600;
  ms += 899999;
  servicesTick(false, true);
  assert(timerSeconds() == 1 && !timerClaim());
  ms++;
  servicesTick(false, true);
  assert(servicesNeedRadio() && timerClaim() && !timerClaim() && !cancelTimer());
  timerComplete(true);
  assert(timerState() == TimerState::Done);
  startTimer(30);
  assert(cancelTimer() && !timerClaim());
  startTimer(45);
  ms += 2700000;
  servicesTick(false, true);
  assert(timerState() == TimerState::Waiting);
  ms += 120001;
  servicesTick(false, true);
  assert(timerState() == TimerState::Failed && !timerClaim());
  puts("NTP, offline buffering, standby samples, DHT errors and timer tests passed.");
}
