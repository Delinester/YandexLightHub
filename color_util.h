// color_util.h - colour conversions used by the UI and the Yandex API
#pragma once
#include <stdint.h>

void     hsvToRgb(int h, int s, int v, uint8_t &r, uint8_t &g, uint8_t &b);  // h 0-360, s/v 0-100
uint16_t hsv565(int h, int s, int v);
uint32_t hsvToRgb24(int h, int s, int v);
void     rgbToHueSat(uint32_t rgb, int &h, int &s);
uint16_t temp565(int kelvin);          // approximate colour of white light
