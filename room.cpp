#include "room.h"
#include "fixture.h"
#include "tft_parallel.h"
#include "widgets.h"
#include "room_art.h"

namespace {
constexpr int TOP = 34, R = 26, SIZE = 2*R+1;
constexpr uint16_t INK = rgb565(18, 28, 40), STEEL = rgb565(137, 165, 186);
uint32_t previous[SOCKET_COUNT];
int previousCount = -1;

uint16_t mix(uint16_t a, uint16_t b, int ratio) {
  int w = 100 - ratio;
  int r = ((a >> 11)*w + (b >> 11)*ratio) / 100;
  int g = (((a >> 5)&63)*w + ((b >> 5)&63)*ratio) / 100;
  int blue = ((a&31)*w + (b&31)*ratio) / 100;
  return (r << 11) | (g << 5) | blue;
}

void drawBulb(int i, bool online, bool on, int bright, uint16_t color) {
  // One small scratch tile. Every redraw restores the wood, rug and brass
  // under the halo, including the pixels used for long-press feedback.
  static uint16_t tile[SIZE * SIZE];
  const Socket &s = sockets[i];
  int x = s.x - R, y = s.y - R;
  uint16_t edge = !online ? C_RED : on ? color : STEEL;
  for (int dy = -R; dy <= R; ++dy) {
    for (int dx = -R; dx <= R; ++dx) {
      int d2 = dx*dx + dy*dy;
      uint16_t pixel = roomArt[(s.y + dy - TOP)*320 + s.x + dx];
      if (d2 <= 17*17) {
        if (on) {
          int dist = (dx+3)*(dx+3) + (dy+4)*(dy+4);
          pixel = mix(color, C_TEXT, 22 + max(0, 70 - dist/2));
        } else pixel = rgb565(35, 50, 65);
      } else if (d2 < 19*19) pixel = INK;
      else if (d2 <= 21*21) pixel = edge;
      else if (on && d2 <= R*R)
        pixel = mix(pixel, color, (R*R-d2)*(25+bright/3)/(R*R-21*21));
      tile[(dy+R)*SIZE + dx+R] = pixel;
    }
  }
  tft.blit(x, y, SIZE, SIZE, tile);
  if (on) {
    for (int j = 0; j < bright; j++) {
      float a = j * (2*PI/100);
      tft.fillCircle(s.x + lroundf(20*sinf(a)), s.y - lroundf(20*cosf(a)), 1, C_TEXT);
    }
  }
  char letter[] = {char('A'+i), 0};
  textIn(x, y, SIZE, SIZE, letter, F_TITLE, on ? INK : C_TEXT);
  if (!online) {
    tft.fillCircle(s.x+14, s.y-14, 8, C_RED);
    textIn(s.x+6, s.y-22, 16, 16, "!", F_BOLD, C_TEXT);
  }
}

void title(int count) {
  tft.fillRect(0, 0, 320, TOP, INK);
  tft.drawLine(19, 10, 12, 17, C_TEXT);
  tft.drawLine(12, 17, 19, 24, C_TEXT);
  textIn(32, 0, 113, TOP, "Living room", F_BOLD, C_TEXT, 0);
  char label[16];
  snprintf(label, sizeof label, "%d/5 on", count);
  textIn(148, 0, 66, TOP, label, F_REG, rgb565(189,210,221));
  tft.fillRoundRect(219, 2, 98, 30, 9, rgb565(53,69,80));
  tft.drawCircle(234, 17, 7, C_ACCENT);
  tft.fillRect(231, 9, 7, 5, rgb565(53,69,80));
  tft.fillRect(233, 8, 2, 10, C_ACCENT);
  textIn(246, 0, 67, TOP, count ? "All off" : "All on", F_BOLD, C_TEXT);
}
}  // namespace

void drawRoom(const Bulb *s, int n, bool full) {
  if (full) tft.blit(0, TOP, 320, 240-TOP, roomArt);
  int count = 0;
  for (int i = 0; i < SOCKET_COUNT; ++i) {
    bool online = i < n && s[i].online;
    bool on = online && s[i].on;
    if (on) ++count;
    uint16_t color = on ? bulbColor(s[i]) : 0;
    int bright = on ? constrain(s[i].bright, 1, 100) : 0;
    uint32_t signature = (uint32_t(online)<<24) | (bright<<16) | color;
    if (full || signature != previous[i]) drawBulb(i, online, on, bright, color);
    previous[i] = signature;
  }
  if (full || count != previousCount) title(count);
  previousCount = count;
}

void drawHoldRing(int slot, unsigned percent) {
  if (percent == 0) {
    previous[slot] = UINT32_MAX;
    stateChanged = true;
    return;
  }
  const Socket &s = sockets[slot];
  for (unsigned j = 0; j < percent; ++j) {
    float a = j * (2*PI/100);
    tft.fillCircle(s.x + lroundf(24*sinf(a)), s.y - lroundf(24*cosf(a)), 1, C_TEXT);
  }
}
