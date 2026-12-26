// widgets.cpp
#include "widgets.h"
#include "tft_parallel.h"
#include "theme.h"
// The fonts are included here only, so their data is stored in flash once
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>

extern const GFXfont *const F_REG   = &FreeSans9pt7b;
extern const GFXfont *const F_BOLD  = &FreeSansBold9pt7b;
extern const GFXfont *const F_TITLE = &FreeSansBold12pt7b;

// align: 0 = left, 1 = centre, 2 = right. Vertically centred in the box.
void textIn(int x, int y, int w, int h, const char *s, const GFXfont *f, uint16_t col, uint8_t align) {
  tft.setFont(f);
  tft.setTextSize(1);
  tft.setTextWrap(false);
  tft.setTextColor(col);
  int16_t bx, by; uint16_t bw, bh;
  tft.getTextBounds(s, 0, 0, &bx, &by, &bw, &bh);
  int cx = align == 0 ? x - bx : align == 1 ? x + ((int)w - (int)bw) / 2 - bx : x + w - (int)bw - bx;
  int cy;
  if (!f) {
    cy = y + (h - 7) / 2;
  } else {
    int16_t hx, hy; uint16_t hw, hh;
    tft.getTextBounds("H", 0, 0, &hx, &hy, &hw, &hh);
    cy = y + (h + hh) / 2;
  }
  tft.setCursor(cx, cy);
  tft.print(s);
}

int textWidth(const char *s, const GFXfont *f) {
  tft.setFont(f);
  int16_t bx, by; uint16_t bw, bh;
  tft.getTextBounds(s, 0, 0, &bx, &by, &bw, &bh);
  return bw;
}

// Shorten text with ".." so it fits in maxW pixels
void fitText(const char *src, char *dst, size_t n, const GFXfont *f, int maxW) {
  strlcpy(dst, src, n);
  if (textWidth(dst, f) <= maxW) return;
  char tmp[40];
  for (size_t len = strlen(dst); len > 1; len--) {
    dst[len - 1] = 0;
    snprintf(tmp, sizeof tmp, "%s..", dst);
    if (textWidth(tmp, f) <= maxW) { strlcpy(dst, tmp, n); return; }
  }
}

void drawSwitch(int x, int y, bool on, bool enabled) {      // 48 x 26
  tft.fillRoundRect(x, y, 48, 26, 13, on ? (enabled ? C_GREEN : C_DIM) : C_SWOFF);
  tft.fillCircle(on ? x + 35 : x + 13, y + 13, 10, enabled ? C_TEXT : rgb565(170, 170, 170));
}

void drawCross(int x, int y, uint16_t c) {
  tft.fillRect(x - 12, y - 1, 25, 3, c);
  tft.fillRect(x - 1, y - 12, 3, 25, c);
}
