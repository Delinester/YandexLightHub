// model.cpp - bulbs, scenes and the state shared by the UI and network tasks
#include "model.h"
#include "color_util.h"

const SceneDef SCENES[] = {
  {nullptr,   "Normal",  rgb565(255, 222, 186)},   // plain white light
  {"party",   "Disco",   rgb565(255, 0, 200)},
  {"alarm",   "Alarm",   rgb565(255, 40, 40)},
  {"siren",   "Siren",   rgb565(60, 90, 255)},
  {"garland", "Garland", rgb565(80, 220, 80)},
  {"neon",    "Neon",    rgb565(0, 230, 255)},
  {"romance", "Romance", rgb565(255, 90, 150)},
  {"candle",  "Candle",  rgb565(255, 140, 30)},
  {"night",   "Night",   rgb565(40, 50, 170)},
  {"movie",   "Movie",   rgb565(90, 90, 210)},
  {"reading", "Reading", rgb565(255, 245, 230)},
  {"rest",    "Relax",   rgb565(60, 200, 170)},
  {"dinner",  "Dinner",  rgb565(255, 170, 80)},
  {"ocean",   "Ocean",   rgb565(0, 120, 255)},
  {"jungle",  "Jungle",  rgb565(30, 170, 60)},
  {"fantasy", "Fantasy", rgb565(190, 80, 255)},
  {"alice",   "Alice",   rgb565(150, 60, 255)},
};
const int NUM_SCENES = sizeof(SCENES) / sizeof(SCENES[0]);

int sceneIndex(const char *id) {
  if (!id) return 0;
  for (int i = 1; i < NUM_SCENES; i++) if (!strcmp(SCENES[i].id, id)) return i;
  return 0;
}

bool sceneOk(const Bulb &b, int i) {
  if (i == 0) return b.hasTemp || b.hasColor;
  return b.sceneMask == 0 || (b.sceneMask & (1UL << i));
}

uint16_t bulbColor(const Bulb &b) {
  switch (b.mode) {
    case CM_HSV:   return hsv565(b.hue, b.sat, 100);
    case CM_TEMP:  return temp565(b.temp);
    case CM_SCENE: return SCENES[b.scene].color;
    default:       return temp565(3400);
  }
}

// ------------------------- shared state ------------------------------
Bulb bulbs[MAX_BULBS];
int bulbCount = 0;
SemaphoreHandle_t stateMutex = nullptr;
volatile bool stateChanged = false;
QueueHandle_t cmdQueue = nullptr;
volatile uint8_t netStatus = NET_CONNECTING;
volatile uint8_t bootState = BOOT_WIFI;
volatile uint32_t bootVer = 0;

static char bootL1[64] = "Starting...", bootL2[64] = "";
static char toastText[64] = "";
static volatile bool toastNew = false;

void modelInit() {
  stateMutex = xSemaphoreCreateMutex();
  cmdQueue = xQueueCreate(10, sizeof(Cmd));
}

int snapshot(Bulb *out) {
  LOCK();
  int n = bulbCount;
  for (int i = 0; i < n; i++) out[i] = bulbs[i];
  UNLOCK();
  return n;
}

void setBoot(uint8_t st, const char *l1, const char *l2) {
  LOCK();
  strlcpy(bootL1, l1, sizeof bootL1);
  strlcpy(bootL2, l2, sizeof bootL2);
  bootState = st;
  bootVer = bootVer + 1;
  UNLOCK();
}

uint8_t getBoot(char *l1, char *l2, size_t n) {
  LOCK();
  strlcpy(l1, bootL1, n);
  strlcpy(l2, bootL2, n);
  uint8_t st = bootState;
  UNLOCK();
  return st;
}

void showToast(const char *msg) {
  LOCK();
  strlcpy(toastText, msg, sizeof toastText);
  toastNew = true;
  UNLOCK();
}

bool takeToast(char *out, size_t n) {
  if (!toastNew) return false;
  LOCK();
  strlcpy(out, toastText, n);
  toastNew = false;
  UNLOCK();
  return true;
}

bool submitCommand(CmdType type, int tgt, int a, int b) {
  Cmd c{type, (int8_t)tgt, (int16_t)a, (int16_t)b};
  if (xQueueSend(cmdQueue, &c, 0) != pdTRUE) { showToast("Busy - try again"); return false; }
  if (type == CMD_REFRESH) return true;
  // Update the screen right away; the network task confirms later
  LOCK();
  for (int i = 0; i < bulbCount; i++) {
    if (tgt >= 0 && tgt != i) continue;
    Bulb &bl = bulbs[i];
    if (!bl.online) continue;
    switch (type) {
      case CMD_POWER:  bl.on = a; break;
      case CMD_BRIGHT: if (!bl.hasBright) continue; bl.bright = constrain(a, bl.bMin, bl.bMax); bl.on = true; break;
      case CMD_HUE:    if (!bl.hasColor) continue; bl.mode = CM_HSV; bl.hue = a; bl.sat = 100; bl.on = true; break;
      case CMD_TEMP:
        if (bl.hasTemp) { bl.mode = CM_TEMP; bl.temp = constrain(a, bl.tMin, bl.tMax); }
        else if (bl.hasColor) { bl.mode = CM_HSV; bl.sat = 0; }
        else continue;
        bl.on = true;
        break;
      case CMD_SCENE:  if (!sceneOk(bl, a)) continue; bl.mode = CM_SCENE; bl.scene = a; bl.on = true; break;
      default: break;
    }
    bl.lastLocal = millis();
  }
  UNLOCK();
  stateChanged = true;
  return true;
}
