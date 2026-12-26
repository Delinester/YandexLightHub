// touchscreen.cpp
#include "touchscreen.h"
#include <Preferences.h>
#include "config.h"
#include "pins.h"
#include "theme.h"
#include "tft_parallel.h"
#include "widgets.h"

struct Cal { int16_t swap, x0, x1, y0, y1; };
static Cal cal;
static Preferences prefs;

static int readAvg(uint8_t pin) {
  analogRead(pin);                      // first sample after switching is noisy
  int s = 0;
  for (int i = 0; i < 4; i++) s += analogRead(pin);
  return s / 4;
}

// Raw 12-bit readings, returns pressure (0 = not touched)
int touchRaw(int &rx, int &ry) {
  pinMode(TS_YP, INPUT); pinMode(TS_YM, INPUT);
  pinMode(TS_XP, OUTPUT); digitalWrite(TS_XP, HIGH);
  pinMode(TS_XM, OUTPUT); digitalWrite(TS_XM, LOW);
  delayMicroseconds(30);
  rx = readAvg(TS_YP);

  pinMode(TS_XP, INPUT); pinMode(TS_XM, INPUT);
  pinMode(TS_YP, OUTPUT); digitalWrite(TS_YP, HIGH);
  pinMode(TS_YM, OUTPUT); digitalWrite(TS_YM, LOW);
  delayMicroseconds(30);
  ry = readAvg(TS_XM);

  pinMode(TS_YP, INPUT); pinMode(TS_XM, INPUT);
  pinMode(TS_XP, OUTPUT); digitalWrite(TS_XP, LOW);
  pinMode(TS_YM, OUTPUT); digitalWrite(TS_YM, HIGH);
  delayMicroseconds(30);
  int z1 = readAvg(TS_XM);
  int z2 = readAvg(TS_YP);
  int z = 4095 - (z2 - z1);

  tft.restorePins();
  if (z < PRESS_MIN || rx < 50 || ry < 50 || rx > 4050 || ry > 4050) return 0;
  return z;
}

// Screen coordinates (0..319, 0..239). Returns false when not touched.
bool touchPoint(int &x, int &y) {
  int rx, ry;
  if (!touchRaw(rx, ry)) return false;
  int a = cal.swap ? ry : rx, b = cal.swap ? rx : ry;
  if (cal.x1 == cal.x0 || cal.y1 == cal.y0) return false;
  x = constrain((int)((long)(a - cal.x0) * 319 / (cal.x1 - cal.x0)), 0, 319);
  y = constrain((int)((long)(b - cal.y0) * 239 / (cal.y1 - cal.y0)), 0, 239);
  return true;
}

void touchInit() {
  analogReadResolution(12);
  cal = {CAL_SWAP, CAL_X0, CAL_X1, CAL_Y0, CAL_Y1};
  if (SCREEN_ROTATION == 3) {                       // 180 degrees: both axes flip
    int16_t t = cal.x0; cal.x0 = cal.x1; cal.x1 = t;
    t = cal.y0; cal.y0 = cal.y1; cal.y1 = t;
  }
  if (prefs.begin("lighthub", true)) {
    if (prefs.getUChar("calrot", 255) == SCREEN_ROTATION && prefs.getBytesLength("cal") == sizeof(Cal))
      prefs.getBytes("cal", &cal, sizeof(Cal));
    prefs.end();
  }

  // Reserve only a sustained press already present at startup for calibration.
  // An ordinary tap on the climate screen always enters the hub.
  int rx, ry;
  uint32_t start = millis();
  while (touchRaw(rx, ry)) {
    if (millis() - start >= 1500) {
      tft.fillScreen(C_BG);
      textIn(0, 100, 320, 30, "Release to calibrate", F_BOLD, C_ACCENT);
      touchWaitRelease();
      touchCalibrate();
      break;
    }
    delay(15);
  }
}

void touchWaitRelease() {
  int rx, ry, c = 0;
  while (c < 10) { if (touchRaw(rx, ry) == 0) c++; else c = 0; delay(10); }
}

static void waitTouchAvg(int &ax, int &ay) {
  long sx = 0, sy = 0;
  int n = 0, rx, ry;
  while (n < 15) {
    if (touchRaw(rx, ry)) { sx += rx; sy += ry; n++; }
    else { n = 0; sx = sy = 0; }
    delay(10);
  }
  ax = sx / n; ay = sy / n;
  touchWaitRelease();
}

void touchCalibrate() {
  const int px[3] = {20, 300, 20}, py[3] = {20, 20, 220};
  int rx[3], ry[3];
  for (int i = 0; i < 3; i++) {
    tft.fillScreen(C_BG);
    textIn(0, 95, 320, 24, "Tap the centre of the cross", F_REG, C_TEXT);
    textIn(0, 120, 320, 20, "(a stylus or fingernail works best)", nullptr, C_DIM);
    drawCross(px[i], py[i], C_RED);
    waitTouchAvg(rx[i], ry[i]);
  }
  bool swap = abs(ry[1] - ry[0]) > abs(rx[1] - rx[0]);
  int aL = swap ? ry[0] : rx[0], aR = swap ? ry[1] : rx[1];
  int bT = swap ? rx[0] : ry[0], bB = swap ? rx[2] : ry[2];
  cal.swap = swap;
  cal.x0 = aL - (aR - aL) * 20 / 280;
  cal.x1 = aR + (aR - aL) * 19 / 280;
  cal.y0 = bT - (bB - bT) * 20 / 200;
  cal.y1 = bB + (bB - bT) * 19 / 200;
  if (prefs.begin("lighthub", false)) {
    prefs.putUChar("calrot", SCREEN_ROTATION);
    prefs.putBytes("cal", &cal, sizeof(Cal));
    prefs.end();
  }
  Serial.printf("Calibration saved: swap=%d x0=%d x1=%d y0=%d y1=%d\n",
                cal.swap, cal.x0, cal.x1, cal.y0, cal.y1);
  tft.fillScreen(C_BG);
  textIn(0, 100, 320, 30, "Calibration saved", F_BOLD, C_GREEN);
  delay(800);
}
