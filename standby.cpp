// standby.cpp
#include "standby.h"
#include "esp_sleep.h"
#include "config.h"
#include "theme.h"
#include "presence.h"
#include "tft_parallel.h"
#include "touchscreen.h"
#include "yandex_api.h"
#include "ui.h"
#include "pins.h"
#include "services.h"
#include "maintenance.h"

static uint32_t lastActivity = 0;

static_assert(STANDBY_LED_INTERVAL_MS == 0 ||
              (STANDBY_LED_PULSE_MS > 0 && STANDBY_LED_PULSE_MS < STANDBY_LED_INTERVAL_MS),
              "Standby LED pulse must be shorter than its interval");

static void indicator(bool on) {
  digitalWrite(PIN_LED, on ? LED_ON_LEVEL : !LED_ON_LEVEL);
}

// Pause between sensor checks. Light sleep only once Wi-Fi is off,
// because the radio cannot keep a connection through light sleep.
static void nap(uint32_t ms) {
#if STANDBY_LIGHT_SLEEP
  if (!servicesNeedRadio() && netIsAsleep()) {
    Serial.flush();
    esp_sleep_enable_timer_wakeup((uint64_t)ms * 1000ULL);
    esp_light_sleep_start();
    return;
  }
#endif
  delay(ms);
}

static void enterStandby() {
  Serial.printf("Standby: nobody within %d cm for %d s\n", WAKE_DISTANCE_CM, STANDBY_DELAY_S);
  if (!presenceSensorAnswers())
    Serial.println("  Note: the distance sensor has never answered - check its wiring (pins.h)");

  indicator(false);
  netSetStandby(!servicesNeedRadio());
  tft.fillScreen(C_BLACK);
  if (tft.hasPowerSwitch()) tft.powerOff();

  bool touched = false;
  int nearInARow = 0;
  uint32_t nextPing = millis() + 100;         // let the last awake ping finish
#if STANDBY_LED_INTERVAL_MS > 0
  bool lit = false;
  uint32_t nextFlash = millis() + STANDBY_LED_INTERVAL_MS;
  uint32_t ledEdge = nextFlash;
#endif
  for (;;) {
    servicesTick(false, true);
    netSetStandby(!servicesNeedRadio());
    if ((int32_t)(millis() - nextPing) >= 0) {
      int cm = presenceMeasure();
      nearInARow = (cm > 0 && cm <= WAKE_DISTANCE_CM) ? nearInARow + 1 : 0;
      if (nearInARow >= 2) break;
#if STANDBY_WAKE_ON_TOUCH
      if (!tft.hasPowerSwitch()) {
        int rx, ry;
        if (touchRaw(rx, ry)) { touched = true; break; }
      }
#endif
      nextPing = millis() + STANDBY_PING_MS;
    }

    // Wake for the next ping or LED edge, whichever comes first. A flash
    // never powers the display or counts as a presence measurement.
    uint32_t now = millis();
    int32_t waitMs = (int32_t)(nextPing - now);
#if STANDBY_LED_INTERVAL_MS > 0
    if ((int32_t)(now - ledEdge) >= 0) {
      lit = !lit;
      indicator(lit);
      if (lit) nextFlash += STANDBY_LED_INTERVAL_MS;
      ledEdge = lit ? now + STANDBY_LED_PULSE_MS : nextFlash;
    }
    waitMs = min(waitMs, (int32_t)(ledEdge - now));
#endif
    if (waitMs > 0) nap(waitMs);
  }

  indicator(false);  // Wake can interrupt a locator pulse.
  Serial.println(touched ? "Wake-up: screen touched" : "Wake-up: someone is near");
  netSetStandby(false);
  if (tft.hasPowerSwitch()) tft.powerOn();
  uiShowClimate(touched);
  lastActivity = millis();
}

void standbyBegin() {
  pinMode(PIN_LED, OUTPUT);
  indicator(false);
  presenceBegin();
  lastActivity = millis();
}

void standbyUpdate() {
  presenceUpdate();
  uint32_t now = millis();
  if (maintenanceActive() || presenceNear()) lastActivity = now;
  uint32_t touch = uiLastTouch();
  if ((int32_t)(touch - lastActivity) > 0) lastActivity = touch;

  if (STANDBY_DELAY_S == 0) return;
  if (now - lastActivity < (uint32_t)STANDBY_DELAY_S * 1000UL) return;
  enterStandby();
}
