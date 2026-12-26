#include "fixture.h"
#include <cassert>
#include <cstdio>

int main() {
  // Discovery order, display names and other rooms must not affect these positions.
  const char *reply[] = {
    BULB_ID_E,
    BULB_ID_B,
    "other-device",
    BULB_ID_D,
    BULB_ID_A,
    BULB_ID_C
  };
  const int slots[] = {4, 1, NO_SOCKET, 3, 0, 2};
  for (int i = 0; i < 6; ++i) assert(socketForId(reply[i]) == slots[i]);
  assert(socketForId("") == NO_SOCKET);
  assert(socketAt(214, 121) == 0);
  assert(socketAt(160, 82) == 1);
  assert(socketAt(106, 121) == 2);
  assert(socketAt(126, 185) == 3);
  assert(socketAt(194, 185) == 4);
  assert(socketAt(160, 139) == ALL_BULBS);
  for (int i = 0; i < SOCKET_COUNT; ++i) {
    for (int y = -25; y <= 25; ++y)
      for (int x = -25; x <= 25; ++x)
        if (x*x + y*y <= 25*25)
          assert(socketAt(sockets[i].x + x, sockets[i].y + y) == i);
  }
  for (int x = 230; x < 317; ++x)
    for (int y = 192; y < 237; ++y) assert(socketAt(x,y) == NO_SOCKET);
  puts("Chandelier IDs, bulb touch areas and desk exclusion passed.");
}
