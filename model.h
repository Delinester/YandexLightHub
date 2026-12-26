// model.h - bulbs, scenes, and the state shared between the UI (core 1)
//           and the network task (core 0). Guard access with LOCK()/UNLOCK().
#pragma once
#include <Arduino.h>
#include "config.h"
#include "theme.h"

// ------------------------------ Scenes ---------------------------------
// SCENES[0] is "Normal" (plain white); the rest are Yandex color_scene ids.
struct SceneDef { const char *id; const char *label; uint16_t color; };
extern const SceneDef SCENES[];
extern const int NUM_SCENES;
int sceneIndex(const char *id);            // 0 if unknown

// ------------------------------- Bulbs ---------------------------------
enum ColorMode : uint8_t { CM_NONE, CM_HSV, CM_TEMP, CM_SCENE };

struct Bulb {
  char id[64] = "";
  char name[28] = "";
  bool online = true, on = false;
  bool hasBright = false, hasColor = false, hasTemp = false, rgbModel = false;
  int bright = 100, bMin = 1, bMax = 100;
  int tMin = 2700, tMax = 6500;
  uint8_t mode = CM_NONE;
  int hue = 30, sat = 0, temp = 4500, scene = 0;
  uint32_t sceneMask = 0;          // bit i = SCENES[i] supported (0 = unknown)
  uint32_t lastLocal = 0;          // millis() of the last change made on the hub
};

bool sceneOk(const Bulb &b, int sceneIdx);
uint16_t bulbColor(const Bulb &b);        // what the bulb looks like, for the UI

extern Bulb bulbs[MAX_BULBS];
extern int bulbCount;
extern SemaphoreHandle_t stateMutex;
#define LOCK()   xSemaphoreTake(stateMutex, portMAX_DELAY)
#define UNLOCK() xSemaphoreGive(stateMutex)
extern volatile bool stateChanged;         // set when the UI should redraw

int snapshot(Bulb *out);                   // thread-safe copy of bulbs[], returns count

// ----------------------------- Commands --------------------------------
enum CmdType : uint8_t { CMD_POWER, CMD_BRIGHT, CMD_HUE, CMD_TEMP, CMD_SCENE, CMD_REFRESH };
struct Cmd { CmdType type; int8_t target; int16_t a; int16_t b; };   // target -1 = all
extern QueueHandle_t cmdQueue;

// Queues a command for the network task and updates bulbs[] right away
// so the screen reacts instantly. target -1 = all bulbs.
bool submitCommand(CmdType type, int target, int a, int b = 0);

// --------------------------- Status / messages --------------------------
enum NetStatus : uint8_t { NET_CONNECTING, NET_OK, NET_BUSY, NET_ERROR, NET_OFFLINE };
extern volatile uint8_t netStatus;

enum BootState : uint8_t { BOOT_WIFI, BOOT_LOADING, BOOT_ERROR, BOOT_READY };
extern volatile uint8_t bootState;
extern volatile uint32_t bootVer;          // changes whenever the boot message changes
void setBoot(uint8_t st, const char *l1, const char *l2 = "");
uint8_t getBoot(char *l1, char *l2, size_t n);

void showToast(const char *msg);           // short message at the bottom of the screen
bool takeToast(char *out, size_t n);       // UI: fetch a pending message

void modelInit();
