// theme.h - colours (RGB565)
#pragma once
#include <stdint.h>

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

constexpr uint16_t C_BLACK   = 0x0000;
constexpr uint16_t C_BG      = rgb565(14, 16, 22);
constexpr uint16_t C_BAR     = rgb565(26, 29, 38);
constexpr uint16_t C_CARD    = rgb565(36, 40, 52);
constexpr uint16_t C_CARDSEL = rgb565(58, 64, 86);
constexpr uint16_t C_ACCENT  = rgb565(255, 176, 32);
constexpr uint16_t C_TEXT    = 0xFFFF;
constexpr uint16_t C_DIM     = rgb565(140, 146, 160);
constexpr uint16_t C_GREEN   = rgb565(52, 199, 89);
constexpr uint16_t C_RED     = rgb565(235, 70, 70);
constexpr uint16_t C_YELLOW  = rgb565(255, 204, 0);
constexpr uint16_t C_SWOFF   = rgb565(78, 84, 100);
