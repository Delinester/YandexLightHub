#pragma once
#include "config.h"
#include <stdint.h>
#include <string.h>

// Fixed positions in the room, also used as the model and command indices.
struct Socket { const char *id; int x, y; };
constexpr Socket sockets[] = {
  {BULB_ID_A, 214, 121},  // A
  {BULB_ID_B, 160,  82},  // B
  {BULB_ID_C, 106, 121},  // C
  {BULB_ID_D, 126, 185},  // D
  {BULB_ID_E, 194, 185},  // E
};
constexpr int SOCKET_COUNT = sizeof sockets / sizeof sockets[0];
constexpr int ALL_BULBS = -1, NO_SOCKET = -2;
constexpr uint32_t BULB_HOLD_MS = 550;

inline int socketForId(const char *id) {
  for (int i = 0; i < SOCKET_COUNT; ++i)
    if (strcmp(id, sockets[i].id) == 0) return i;
  return NO_SOCKET;
}

inline int socketAt(int x, int y) {
  for (int i = 0; i < SOCKET_COUNT; ++i) {
    int dx = x - sockets[i].x, dy = y - sockets[i].y;
    if (dx*dx + dy*dy <= 25*25) return i;
  }
  return (x-160)*(x-160) + (y-139)*(y-139) <= 24*24 ? ALL_BULBS : NO_SOCKET;
}
