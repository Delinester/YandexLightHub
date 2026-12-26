// color_util.cpp
#include <Arduino.h>
#include "color_util.h"
#include "theme.h"

void hsvToRgb(int h, int s, int v, uint8_t &r, uint8_t &g, uint8_t &b) {
  float hh = ((h % 360 + 360) % 360) / 60.0f, ss = s / 100.0f, vv = v / 100.0f;
  int i = (int)hh;
  float f = hh - i, p = vv * (1 - ss), q = vv * (1 - ss * f), t = vv * (1 - ss * (1 - f));
  float rr, gg, bb;
  switch (i) {
    case 0:  rr = vv; gg = t;  bb = p;  break;
    case 1:  rr = q;  gg = vv; bb = p;  break;
    case 2:  rr = p;  gg = vv; bb = t;  break;
    case 3:  rr = p;  gg = q;  bb = vv; break;
    case 4:  rr = t;  gg = p;  bb = vv; break;
    default: rr = vv; gg = p;  bb = q;  break;
  }
  r = rr * 255; g = gg * 255; b = bb * 255;
}

uint16_t hsv565(int h, int s, int v) {
  uint8_t r, g, b;
  hsvToRgb(h, s, v, r, g, b);
  return rgb565(r, g, b);
}

uint32_t hsvToRgb24(int h, int s, int v) {
  uint8_t r, g, b;
  hsvToRgb(h, s, v, r, g, b);
  return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
}

void rgbToHueSat(uint32_t rgb, int &h, int &s) {
  float r = ((rgb >> 16) & 255) / 255.0f, g = ((rgb >> 8) & 255) / 255.0f, b = (rgb & 255) / 255.0f;
  float mx = max(r, max(g, b)), mn = min(r, min(g, b)), d = mx - mn;
  s = mx <= 0 ? 0 : (int)(d / mx * 100);
  float hh = 0;
  if (d > 0) {
    if (mx == r)      hh = 60 * fmodf((g - b) / d, 6);
    else if (mx == g) hh = 60 * ((b - r) / d + 2);
    else              hh = 60 * ((r - g) / d + 4);
  }
  if (hh < 0) hh += 360;
  h = (int)hh;
}

uint16_t temp565(int k) {
  static const int K[] = {1500, 2700, 3400, 4500, 5600, 6500, 9000};
  static const uint8_t R[] = {255, 255, 255, 255, 255, 255, 205};
  static const uint8_t G[] = {120, 172, 196, 222, 238, 246, 220};
  static const uint8_t B[] = {20, 90, 140, 190, 226, 250, 255};
  if (k <= K[0]) return rgb565(R[0], G[0], B[0]);
  for (int i = 1; i < 7; i++) {
    if (k <= K[i]) {
      float f = (float)(k - K[i - 1]) / (K[i] - K[i - 1]);
      return rgb565(R[i - 1] + f * (R[i] - R[i - 1]), G[i - 1] + f * (G[i] - G[i - 1]),
                    B[i - 1] + f * (B[i] - B[i - 1]));
    }
  }
  return rgb565(R[6], G[6], B[6]);
}
