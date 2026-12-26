// presence.cpp
#include "presence.h"
#include "config.h"
#include "pins.h"
#include "soc/soc.h"
#include "soc/gpio_reg.h"

static const uint32_t PING_MS     = 100;   // HC-SR04 needs >= 60 ms between pings
static const uint32_t TIMEOUT_MS  = 40;    // longest echo pulse the sensor gives
static const int      MIN_CM      = 2;     // closer than this is noise
static const int      MAX_CM      = 400;   // the sensor's range

static volatile uint32_t riseUs = 0;       // when ECHO went high (0 = not yet)
static volatile uint32_t echoUs = 0;       // length of the last complete pulse
static volatile bool     echoDone = false;
static volatile uint32_t echoCount = 0;

static bool waiting = false;
static uint32_t trigMs = 0, lastPingMs = 0;
#if SENSOR_DEBUG
static uint32_t lastDebugMs = 0;
#endif
static int lastCm = -1, nearCount = 0;

static void IRAM_ATTR echoIsr() {
  uint32_t t = micros();
#if PIN_US_ECHO < 32
  bool high = (REG_READ(GPIO_IN_REG) >> PIN_US_ECHO) & 1;
#else
  bool high = (REG_READ(GPIO_IN1_REG) >> (PIN_US_ECHO - 32)) & 1;
#endif
  if (high) {
    riseUs = t;
  } else if (riseUs) {             // ignore a falling edge left over from an old ping
    echoUs = t - riseUs;
    riseUs = 0;
    echoDone = true;
    echoCount = echoCount + 1;
  }
}

static void trigger() {
  echoDone = false;
  riseUs = 0;
  digitalWrite(PIN_US_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_US_TRIG, LOW);
  trigMs = millis();
  waiting = true;
}

static void record(int cm) {
  if (cm < MIN_CM || cm > MAX_CM) cm = -1;
  lastCm = cm;
  if (cm > 0 && cm <= WAKE_DISTANCE_CM) { if (nearCount < 100) nearCount++; }
  else nearCount = 0;
#if SENSOR_DEBUG
  if (millis() - lastDebugMs > 500) {
    lastDebugMs = millis();
    if (cm < 0) Serial.println("Distance: nothing in range");
    else Serial.printf("Distance: %d cm%s\n", cm, cm <= WAKE_DISTANCE_CM ? "  (near)" : "");
  }
#endif
}

void presenceBegin() {
  pinMode(PIN_US_TRIG, OUTPUT);
  digitalWrite(PIN_US_TRIG, LOW);
  pinMode(PIN_US_ECHO, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_US_ECHO), echoIsr, CHANGE);
}

void presenceUpdate() {
  uint32_t now = millis();
  if (waiting) {
    if (echoDone)                       { waiting = false; record(echoUs / 58); }
    else if (now - trigMs > TIMEOUT_MS) { waiting = false; record(-1); }
  }
  if (!waiting && now - lastPingMs >= PING_MS) {
    lastPingMs = now;
    trigger();
  }
}

int presenceMeasure() {
  trigger();
  // Only wait as long as an echo from WAKE_DISTANCE_CM (+ margin) takes
  const uint32_t limitUs = (uint32_t)(WAKE_DISTANCE_CM + 60) * 58 + 1500;
  uint32_t t0 = micros();
  while (!echoDone && micros() - t0 < limitUs) delayMicroseconds(100);
  waiting = false;
  record(echoDone ? (int)(echoUs / 58) : -1);
  return lastCm;
}

int presenceDistanceCm() { return lastCm; }
bool presenceNear() { return nearCount >= 2; }
bool presenceSensorAnswers() { return echoCount > 0; }
