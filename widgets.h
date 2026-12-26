// widgets.h - fonts and small drawing helpers shared by all screens
#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>

extern const GFXfont *const F_REG;     // FreeSans 9pt
extern const GFXfont *const F_BOLD;    // FreeSansBold 9pt
extern const GFXfont *const F_TITLE;   // FreeSansBold 12pt
// nullptr = the small built-in 6x8 font

// Text in a box. align: 0 = left, 1 = centre, 2 = right; always vertically centred.
void textIn(int x, int y, int w, int h, const char *s, const GFXfont *f, uint16_t col, uint8_t align = 1);
int  textWidth(const char *s, const GFXfont *f);
void fitText(const char *src, char *dst, size_t n, const GFXfont *f, int maxW);  // adds ".." if too long
void drawSwitch(int x, int y, bool on, bool enabled = true);                     // 48 x 26 toggle
void drawCross(int x, int y, uint16_t c);
