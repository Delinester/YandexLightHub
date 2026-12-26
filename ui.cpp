// ui.cpp - climate welcome screen, light controls and touch handling
#include "ui.h"
#include "fixture.h"
#include "room.h"
#include "climate.h"
#include "services.h"
#include "config.h"
#include "model.h"
#include "theme.h"
#include "color_util.h"
#include "widgets.h"
#include "tft_parallel.h"
#include "touchscreen.h"

enum Screen : uint8_t { SCR_CLIMATE, SCR_LOADING, SCR_LIGHTS, SCR_COLOR, SCR_MODES };
static Screen screen = SCR_CLIMATE;
static uint32_t drawnBootVer;
static int target = -1;          // -1 = all bulbs, otherwise bulb index
static int held = NO_SOCKET;
static uint32_t holdStart;
static int modesPage = 0;

enum Drag : uint8_t { DRAG_NONE, DRAG_BRIGHT, DRAG_HUE };
static Drag dragging = DRAG_NONE;
static int dragVal = 0;

static bool toastShown = false;
static uint32_t toastUntil = 0;
static bool ignoreTouch = false;     // swallow touches until the finger lifts
static uint32_t lastTouchMs = 0;

// What the current target looks like (one bulb, or all of them combined)
struct TargetView {
  int onCount = 0, total = 0;
  bool anyOn = false, anyOnline = false;
  int bright = 100;
  bool hasBright = false, hasColor = false, hasTemp = false;
  uint8_t mode = CM_NONE;
  int hue = 0, sat = 0, temp = 4500, scene = 0;
  uint32_t sceneMask = 0;
  bool scenesUnknown = false;
};

static TargetView targetView(const Bulb *s, int n) {
  TargetView v;
  int from = target >= 0 ? target : 0, to = target >= 0 ? target + 1 : n;
  long bSum = 0; int bCnt = 0;
  bool first = true;
  for (int i = from; i < to && i < n; i++) {
    const Bulb &b = s[i];
    if (!b.online) continue;
    v.total++;
    if (b.on) { v.onCount++; v.anyOn = true; }
    if (b.online) v.anyOnline = true;
    v.hasBright |= b.hasBright; v.hasColor |= b.hasColor; v.hasTemp |= b.hasTemp;
    if (b.sceneMask == 0) v.scenesUnknown = true;
    v.sceneMask |= b.sceneMask;
    if (b.hasBright && (b.on || target >= 0)) { bSum += b.bright; bCnt++; }
    if (b.on || target >= 0) {
      if (first) { v.mode = b.mode; v.hue = b.hue; v.sat = b.sat; v.temp = b.temp; v.scene = b.scene; first = false; }
      else if (b.mode != v.mode ||
               (b.mode == CM_HSV && abs(b.hue - v.hue) > 10) ||
               (b.mode == CM_TEMP && abs(b.temp - v.temp) > 200) ||
               (b.mode == CM_SCENE && b.scene != v.scene)) v.mode = CM_NONE;
    }
  }
  if (bCnt) v.bright = bSum / bCnt;
  return v;
}

static bool viewSceneOk(const TargetView &v, int i) {
  if (i == 0) return v.hasTemp || v.hasColor;
  return v.scenesUnknown || (v.sceneMask & (1UL << i));
}

// Color and Modes always operate on the target picked in the room.
static void drawTabs() {
  tft.fillRect(0, 0, 320, 36, C_BG);
  textIn(0, 0, 100, 35, "< Room", F_BOLD, C_ACCENT);
  bool color = screen == SCR_COLOR;
  textIn(106, 0, 102, 35, "Color", F_BOLD, color ? C_TEXT : C_DIM);
  textIn(208, 0, 110, 35, "Modes", F_BOLD, color ? C_DIM : C_TEXT);
  tft.fillRect(color ? 121 : 227, 32, 72, 3, C_ACCENT);
}

static void drawTargetBar(const Bulb *s, const TargetView &v) {
  tft.fillRoundRect(8, 42, 304, 42, 9, C_CARD);
  bool group = target < 0;
  tft.fillCircle(28, 63, 10, group ? C_ACCENT : bulbColor(s[target]));
  char name[] = "Bulb A";
  if (!group) name[5] += target;
  textIn(48, 42, 110, 42, group ? "All bulbs" : name, F_BOLD, C_TEXT, 0);
  if (!v.anyOnline) {
    textIn(160, 42, 146, 42, "Offline", F_BOLD, C_RED);
    return;
  }
  for (int j = 0; j < 2; ++j) {
    bool active = j ? !v.anyOn : v.onCount == v.total;
    int x = 163 + 73*j;
    tft.fillRoundRect(x, 46, 70, 34, 7, active ? C_GREEN : C_CARDSEL);
    textIn(x, 46, 70, 34, j ? "Off" : "On", F_BOLD, active ? C_BG : C_TEXT);
  }
}

static const int SL_Y = 96, SL_H = 34, SL_X = 50, SL_W = 192;
static const int HUE_Y = 142, HUE_H = 34, HUE_X = 12, HUE_W = 296;
static const int WH_Y = 189;
struct White { int k; const char *label; };
static const White WHITES[5] = {{2700, "Warm"}, {3400, "Soft"}, {4500, "White"}, {5600, "Day"}, {6500, "Cold"}};

static int sliderX(int v) { return SL_X + (constrain(v, 1, 100) - 1) * SL_W / 99; }
static int xToBright(int x) { return constrain(1 + (x - SL_X) * 99 / SL_W, 1, 100); }

static void drawSlider(int v, bool enabled) {
  int cy = SL_Y + SL_H / 2;
  char buf[8];
  tft.fillRect(0, SL_Y, 320, SL_H, C_BG);
  uint16_t ic = enabled ? C_ACCENT : C_DIM;           // little sun icon
  tft.fillCircle(26, cy, 6, ic);
  for (int k = 0; k < 8; k++) {
    float a = k * PI / 4;
    tft.drawLine(26 + cos(a) * 9, cy + sin(a) * 9, 26 + cos(a) * 13, cy + sin(a) * 13, ic);
  }
  int kx = sliderX(v);
  tft.fillRoundRect(SL_X, cy - 5, SL_W, 10, 5, C_SWOFF);
  tft.fillRoundRect(SL_X, cy - 5, max(10, kx - SL_X), 10, 5, ic);
  tft.fillCircle(kx, cy, 11, enabled ? C_TEXT : C_DIM);
  snprintf(buf, sizeof buf, "%d%%", v);
  textIn(264, SL_Y, 50, SL_H, buf, F_BOLD, enabled ? C_TEXT : C_DIM, 2);
}

static int xToHue(int x) { return constrain((x - HUE_X) * 360 / HUE_W, 0, 359); }

static void drawHueBar(const TargetView &v, int markHue) {
  bool en = v.hasColor;
  tft.fillRect(0, HUE_Y - 2, 320, HUE_H + 4, C_BG);
  tft.startWrite();
  for (int i = 0; i < HUE_W; i++)
    tft.writeFastVLine(HUE_X + i, HUE_Y + 2, HUE_H - 4, hsv565(i * 360 / HUE_W, en ? 100 : 25, en ? 100 : 45));
  tft.endWrite();
  if (markHue < 0 && v.mode == CM_HSV && v.sat > 20) markHue = v.hue;
  if (markHue >= 0) {
    int mx = HUE_X + markHue * HUE_W / 360;
    tft.drawRect(mx - 4, HUE_Y - 2, 9, HUE_H + 4, C_TEXT);
    tft.drawRect(mx - 3, HUE_Y - 1, 7, HUE_H + 2, C_BG);
  }
}

static void drawWhites(const TargetView &v) {
  bool en = v.hasTemp || v.hasColor;
  tft.fillRect(0, WH_Y - 2, 320, 240 - WH_Y + 2, C_BG);
  for (int i = 0; i < 5; i++) {
    int x = 8 + i * 61;
    bool sel = v.mode == CM_TEMP && abs(v.temp - WHITES[i].k) < 300;
    if (sel) tft.fillRoundRect(x - 2, WH_Y - 2, 60, 47, 7, C_ACCENT);
    tft.fillRoundRect(x, WH_Y, 56, 43, 6, en ? temp565(WHITES[i].k) : C_CARD);
    textIn(x, WH_Y, 56, 43, WHITES[i].label, F_REG, en ? C_BG : C_DIM);
  }
}

// --------------------------- Modes screen ------------------------------
static const int MG_Y = 92, MG_BW = 75, MG_BH = 45, MG_GX = 3, MG_GY = 4;

static int slotItem(int slot) {           // which scene is in a grid slot (-1 empty, -2 nav)
  if (slot == 11) return -2;
  int item = modesPage == 0 ? slot : 11 + slot;
  return item < NUM_SCENES ? item : -1;
}

static void drawModeGrid(const TargetView &v) {
  tft.fillRect(0, MG_Y - 4, 320, 240 - MG_Y + 4, C_BG);
  for (int slot = 0; slot < 12; slot++) {
    int x = 6 + (slot % 4) * (MG_BW + MG_GX), y = MG_Y + (slot / 4) * (MG_BH + MG_GY);
    int item = slotItem(slot);
    if (item == -1) continue;
    if (item == -2) {
      tft.fillRoundRect(x, y, MG_BW, MG_BH, 8, C_CARDSEL);
      textIn(x, y, MG_BW, MG_BH, modesPage == 0 ? "More >" : "< Back", F_BOLD, C_ACCENT);
      continue;
    }
    const SceneDef &sd = SCENES[item];
    bool ok = viewSceneOk(v, item);
    bool active = item > 0 && v.mode == CM_SCENE && v.scene == item && v.anyOn;
    tft.fillRoundRect(x, y, MG_BW, MG_BH, 8, active ? C_ACCENT : C_CARD);
    if (!active) tft.fillRoundRect(x + 8, y + 6, MG_BW - 16, 5, 2, ok ? sd.color : C_SWOFF);
    textIn(x, y + 8, MG_BW, MG_BH - 8, sd.label, F_REG, active ? C_BG : ok ? C_TEXT : C_SWOFF);
  }
}

// --------------------------- Screen drawing ----------------------------
static void drawScreen(bool full) {
  Bulb s[MAX_BULBS];
  int n = snapshot(s);
  if (full) toastShown = false;
  if (screen == SCR_LIGHTS) {
    drawRoom(s, n, full);
    return;
  }
  if (full) {
    tft.fillScreen(C_BG);
    drawTabs();
  }
  TargetView v = targetView(s, n);
  drawTargetBar(s, v);
  if (screen == SCR_COLOR) {
    drawSlider(dragging == DRAG_BRIGHT ? dragVal : v.bright, v.hasBright);
    drawHueBar(v, dragging == DRAG_HUE ? dragVal : -1);
    drawWhites(v);
  } else {
    drawModeGrid(v);
  }
}

static void drawBoot() {
  char l1[64], l2[64];
  uint8_t st = getBoot(l1, l2, sizeof l1);
  tft.fillScreen(C_BG);
  textIn(0, 0, 75, 36, "< Back", F_BOLD, C_ACCENT);
  textIn(0, 60, 320, 34, "Yandex Light Hub", F_TITLE, C_ACCENT);
  textIn(0, 112, 320, 24, l1, F_REG, st == BOOT_ERROR ? C_RED : C_TEXT);
  textIn(0, 138, 320, 24, l2, F_REG, C_DIM);
}


static void openEditor(int slot) {
  held = NO_SOCKET;
  ignoreTouch = true;  // lifting a long press must not move a slider
  target = slot;
  modesPage = 0;
  screen = SCR_COLOR;
  drawScreen(true);
}

static void cancelHold() {
  if (held >= 0) drawHoldRing(held, 0);
  held = NO_SOCKET;
}

static void roomPress(int x, int y, const Bulb *s, int n) {
  if (y < 34) {
    if (x < 38) uiShowClimate(true);
    else if (x >= 218) {
      bool anyOn = false, available = false;
      for (int i = 0; i < n; ++i) if (s[i].online) {
        available = true;
        anyOn |= s[i].on;
      }
      if (available) submitCommand(CMD_POWER, ALL_BULBS, !anyOn);
      else showToast("No bulbs online");
    } else if (x >= 143) {
      submitCommand(CMD_REFRESH, ALL_BULBS, 0);
      showToast("Refreshing...");
    }
    return;
  }
  int slot = socketAt(x, y);
  if (slot == ALL_BULBS) openEditor(slot);
  if (slot < 0) return;
  if (slot >= n || !s[slot].id[0]) { showToast("Bulb ID not found"); return; }
  if (!s[slot].online) { showToast("Bulb offline"); return; }
  held = slot;  // commit a tap only after release
  holdStart = millis();
}

static void onPress(int x, int y) {
  if (screen == SCR_CLIMATE) {
    if (!climatePress(x, y)) return;
    // Do not pass the opening tap through to a light switch.
    ignoreTouch = true;
    screen = SCR_LOADING;
    drawnBootVer = bootVer - 1;  // force the current connection message
    return;
  }
  if (screen == SCR_LOADING) {
    if (x < 80 && y < 40) uiShowClimate(true);
    return;
  }

  Bulb s[MAX_BULBS];
  int n = snapshot(s);

  if (screen == SCR_LIGHTS) { roomPress(x, y, s, n); return; }
  if (y < 38) {
    Screen next = x < 104 ? SCR_LIGHTS : x < 208 ? SCR_COLOR : SCR_MODES;
    if (next != screen) { screen = next; drawScreen(true); }
    return;
  }

  TargetView v = targetView(s, n);
  if (!v.anyOnline) { showToast("No bulbs online"); return; }
  if (y >= 42 && y < 84 && x >= 160) {
    submitCommand(CMD_POWER, target, x < 235);
    return;
  }
  if (screen == SCR_COLOR) {
    if (y >= SL_Y - 3 && y < SL_Y + SL_H + 3 && x >= SL_X - 20) {
      if (!v.hasBright) { showToast("No brightness control"); return; }
      dragging = DRAG_BRIGHT; dragVal = xToBright(x);
      drawSlider(dragVal, true);
    } else if (y >= HUE_Y - 2 && y < HUE_Y + HUE_H + 4) {
      if (!v.hasColor) { showToast("This bulb has no colour"); return; }
      dragging = DRAG_HUE; dragVal = xToHue(x);
      drawHueBar(v, dragVal);
    } else if (y >= WH_Y - 4) {
      if (!(v.hasTemp || v.hasColor)) { showToast("Not supported by this bulb"); return; }
      int i = constrain((x - 8) / 61, 0, 4);
      submitCommand(CMD_TEMP, target, WHITES[i].k);
    }
    return;
  }

  if (screen == SCR_MODES && y >= MG_Y) {
    int col = constrain((x - 6) / (MG_BW + MG_GX), 0, 3);
    int row = constrain((y - MG_Y) / (MG_BH + MG_GY), 0, 2);
    int item = slotItem(row * 4 + col);
    if (item == -2) { modesPage ^= 1; drawModeGrid(v); return; }
    if (item < 0) return;
    if (!viewSceneOk(v, item)) { showToast("Not supported by this bulb"); return; }
    if (item == 0) submitCommand(CMD_TEMP, target, 4500);
    else submitCommand(CMD_SCENE, target, item);
  }
}

static void onDrag(int x, int y) {
  if (held >= 0) {
    if (socketAt(x, y) != held) { cancelHold(); return; }
    uint32_t elapsed = millis() - holdStart;
    if (elapsed >= BULB_HOLD_MS) {
      Bulb s[MAX_BULBS];
      int n = snapshot(s);
      if (held < n && s[held].online) openEditor(held);
      else { cancelHold(); showToast("Bulb offline"); }
    } else {
      drawHoldRing(held, 1 + 99 * elapsed / BULB_HOLD_MS);
    }
    return;
  }
  if (dragging == DRAG_BRIGHT) {
    int v = xToBright(x);
    if (v != dragVal) { dragVal = v; drawSlider(v, true); }
  } else if (dragging == DRAG_HUE) {
    int h = xToHue(x);
    if (abs(h - dragVal) >= 2) {
      dragVal = h;
      Bulb s[MAX_BULBS];
      int n = snapshot(s);
      drawHueBar(targetView(s, n), h);
    }
  }
}

static void onRelease() {
  if (held >= 0) {
    int slot = held;
    cancelHold();
    Bulb s[MAX_BULBS];
    int n = snapshot(s);
    if (slot < n && s[slot].online) submitCommand(CMD_POWER, slot, !s[slot].on);
    else showToast("Bulb offline");
    return;
  }
  if (dragging == DRAG_BRIGHT) {
    dragging = DRAG_NONE;
    submitCommand(CMD_BRIGHT, target, dragVal);
  } else if (dragging == DRAG_HUE) {
    dragging = DRAG_NONE;
    Bulb s[MAX_BULBS];
    int n = snapshot(s);
    submitCommand(CMD_HUE, target, dragVal, targetView(s, n).bright);
  }
}

static void handleTouch() {
  static uint32_t last = 0;
  static bool pressed = false;
  static int downCnt = 0, upCnt = 0;
  if (millis() - last < 15) return;
  last = millis();
  int x, y;
  if (touchPoint(x, y)) {
    lastTouchMs = millis();
    upCnt = 0;
    if (ignoreTouch) return;                  // e.g. the tap that woke the hub up
    if (!pressed) {
      if (++downCnt >= 2) { pressed = true; onPress(x, y); }
    } else {
      if (screen == SCR_CLIMATE) climateHold(x, y);
      else onDrag(x, y);
    }
  } else {
    downCnt = 0;
    if (upCnt < 3) ++upCnt;
    if (upCnt == 3) {          // released for 3 polls in a row
      ignoreTouch = false;
      if (pressed) {
        pressed = false;
        if (screen == SCR_CLIMATE) climateRelease();
        else onRelease();
      }
    }
  }
}

// ================================ public ================================
void uiBegin() {
  climateBegin();
  uiShowClimate(false);
}

void uiShowClimate(bool wakingTouch) {
  screen = SCR_CLIMATE;
  held = NO_SOCKET;
  dragging = DRAG_NONE;
  toastShown = false;
  ignoreTouch = wakingTouch;
  lastTouchMs = millis();
  climateShow();
}

void uiLoop() {
  handleTouch();
  if (screen == SCR_CLIMATE) {
    climateUpdate();
    return;  // network changes and toasts must not overwrite the readings
  }
  servicesTick(false, false);
  if (screen == SCR_LOADING) {
    if (bootState != BOOT_READY) {
      if (bootVer != drawnBootVer) { drawnBootVer = bootVer; drawBoot(); }
      return;
    }
    screen = SCR_LIGHTS;
    stateChanged = false;
    drawScreen(true);
  }

  char msg[64];
  if (takeToast(msg, sizeof msg)) {
    tft.fillRoundRect(16, 196, 288, 38, 8, C_CARDSEL);
    tft.drawRoundRect(16, 196, 288, 38, 8, C_ACCENT);
    textIn(16, 196, 288, 38, msg, F_REG, C_TEXT);
    toastShown = true;
    toastUntil = millis() + 2500;
  }
  if (toastShown && (int32_t)(millis() - toastUntil) > 0 && dragging == DRAG_NONE) {
    toastShown = false;
    stateChanged = false;
    drawScreen(true);
  }

  if (stateChanged && !toastShown && dragging == DRAG_NONE) {
    stateChanged = false;
    drawScreen(false);
  }
}

uint32_t uiLastTouch() { return lastTouchMs; }
