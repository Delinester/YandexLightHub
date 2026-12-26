// tft_parallel.cpp
#include "tft_parallel.h"
#include "pins.h"
#include "soc/soc.h"
#include "soc/gpio_reg.h"

ParallelTFT tft;

// ---------------------- fast bus access -------------------------------
static const uint8_t DATA_PINS[8] = {PIN_D0, PIN_D1, PIN_D2, PIN_D3,
                                     PIN_D4, PIN_D5, PIN_D6, PIN_D7};
static uint32_t busLut[256];                         // byte -> GPIO set mask
static uint32_t busMask = 0;
static const uint32_t WR1 = 1UL << (PIN_WR - 32);   // in the GPIO_OUT1 register
static const uint32_t DC1 = 1UL << (PIN_DC - 32);
static const uint32_t CS0 = 1UL << PIN_CS;          // in the GPIO_OUT register

#define NOP8 __asm__ __volatile__("nop;nop;nop;nop;nop;nop;nop;nop;")

static inline void busPut(uint8_t b) {
  REG_WRITE(GPIO_OUT_W1TC_REG, busMask);
  REG_WRITE(GPIO_OUT_W1TS_REG, busLut[b]);
}

static inline void busWrite(uint8_t b) {
  REG_WRITE(GPIO_OUT1_W1TC_REG, WR1);   // WR low
  busPut(b);
  NOP8;
  REG_WRITE(GPIO_OUT1_W1TS_REG, WR1);   // data latched on the rising edge
  NOP8;
}

static inline void cmdByte(uint8_t c) {
  REG_WRITE(GPIO_OUT1_W1TC_REG, DC1);
  busWrite(c);
  REG_WRITE(GPIO_OUT1_W1TS_REG, DC1);
}

// ---------------------- setup / power ---------------------------------
void ParallelTFT::begin() {
  if (hasPowerSwitch()) {
    pinMode(PIN_DISPLAY_POWER, OUTPUT);
    digitalWrite(PIN_DISPLAY_POWER, DISPLAY_POWER_ON);
    delay(50);
  }
  busMask = 0;
  for (int i = 0; i < 8; i++) busMask |= 1UL << DATA_PINS[i];
  for (int b = 0; b < 256; b++) {
    uint32_t m = 0;
    for (int i = 0; i < 8; i++) if (b & (1 << i)) m |= 1UL << DATA_PINS[i];
    busLut[b] = m;
  }
  depth = 0;
  restorePins();
  pinMode(PIN_RST, OUTPUT);
  digitalWrite(PIN_RST, HIGH); delay(5);
  digitalWrite(PIN_RST, LOW);  delay(20);
  digitalWrite(PIN_RST, HIGH); delay(150);
  command(0x01); delay(150);                             // software reset
  command(0x11); delay(120);                             // sleep out
  startWrite(); cmdByte(0x3A); busWrite(0x55); endWrite(); // 16-bit colour
  setRotation(0);                                        // call setRotation() after begin()
  fillScreen(0x0000);                                    // clear the memory, then
  command(0x29); delay(20);                              // switch the panel on
}

void ParallelTFT::restorePins() {
  for (int i = 0; i < 8; i++) pinMode(DATA_PINS[i], OUTPUT);
  pinMode(PIN_CS, OUTPUT); digitalWrite(PIN_CS, HIGH);
  pinMode(PIN_DC, OUTPUT); digitalWrite(PIN_DC, HIGH);
  pinMode(PIN_WR, OUTPUT); digitalWrite(PIN_WR, HIGH);
  pinMode(PIN_RD, OUTPUT); digitalWrite(PIN_RD, HIGH);
}

bool ParallelTFT::hasPowerSwitch() const { return PIN_DISPLAY_POWER >= 0; }

void ParallelTFT::powerOff() {
  if (!hasPowerSwitch()) return;
  // Inputs, so the ESP32 doesn't feed the unpowered shield through its pins
  for (int i = 0; i < 8; i++) pinMode(DATA_PINS[i], INPUT);
  pinMode(PIN_CS, INPUT); pinMode(PIN_DC, INPUT); pinMode(PIN_WR, INPUT);
  pinMode(PIN_RD, INPUT); pinMode(PIN_RST, INPUT);
  digitalWrite(PIN_DISPLAY_POWER, !DISPLAY_POWER_ON);
}

void ParallelTFT::powerOn() {
  if (!hasPowerSwitch()) return;
  uint8_t r = rotation;
  begin();
  setRotation(r);
}

// ---------------------- Adafruit_GFX hooks ----------------------------
void ParallelTFT::command(uint8_t c) { startWrite(); cmdByte(c); endWrite(); }

void ParallelTFT::setRotation(uint8_t r) {
  Adafruit_GFX::setRotation(r);
  static const uint8_t madctl[4] = {0x48, 0x28, 0x88, 0xE8};
  startWrite(); cmdByte(0x36); busWrite(madctl[rotation]); endWrite();
}

void ParallelTFT::startWrite() { if (depth++ == 0) REG_WRITE(GPIO_OUT_W1TC_REG, CS0); }
void ParallelTFT::endWrite() {
  if (depth > 0 && --depth == 0) REG_WRITE(GPIO_OUT_W1TS_REG, CS0);
}

void ParallelTFT::writePixel(int16_t x, int16_t y, uint16_t c) {
  if (x < 0 || y < 0 || x >= _width || y >= _height) return;
  setWindow(x, y, x, y);
  busWrite(c >> 8);
  busWrite(c & 0xFF);
}

void ParallelTFT::writeFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
  if (w < 0) { x += w + 1; w = -w; }
  if (h < 0) { y += h + 1; h = -h; }
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > _width)  w = _width - x;
  if (y + h > _height) h = _height - y;
  if (w <= 0 || h <= 0) return;
  setWindow(x, y, x + w - 1, y + h - 1);
  pushColor(c, (uint32_t)w * h);
}

void ParallelTFT::writeFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) { writeFillRect(x, y, w, 1, c); }
void ParallelTFT::writeFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) { writeFillRect(x, y, 1, h, c); }
void ParallelTFT::drawPixel(int16_t x, int16_t y, uint16_t c) { startWrite(); writePixel(x, y, c); endWrite(); }
void ParallelTFT::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
  startWrite(); writeFillRect(x, y, w, h, c); endWrite();
}
void ParallelTFT::drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) { fillRect(x, y, w, 1, c); }
void ParallelTFT::drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) { fillRect(x, y, 1, h, c); }
void ParallelTFT::fillScreen(uint16_t c) { fillRect(0, 0, _width, _height, c); }

void ParallelTFT::setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
  cmdByte(0x2A); busWrite(x0 >> 8); busWrite(x0 & 0xFF); busWrite(x1 >> 8); busWrite(x1 & 0xFF);
  cmdByte(0x2B); busWrite(y0 >> 8); busWrite(y0 & 0xFF); busWrite(y1 >> 8); busWrite(y1 & 0xFF);
  cmdByte(0x2C);
}

void ParallelTFT::pushColor(uint16_t c, uint32_t n) {
  uint8_t hi = c >> 8, lo = c & 0xFF;
  if (hi == lo) {                 // same byte twice: set the bus once, just strobe WR
    busPut(hi);
    for (uint32_t i = 0; i < n * 2; i++) {
      REG_WRITE(GPIO_OUT1_W1TC_REG, WR1); NOP8;
      REG_WRITE(GPIO_OUT1_W1TS_REG, WR1); NOP8;
    }
  } else {
    for (uint32_t i = 0; i < n; i++) { busWrite(hi); busWrite(lo); }
  }
}

void ParallelTFT::blit(int x, int y, int w, int h, const uint16_t *pixels) {
  if (x < 0 || y < 0 || w <= 0 || h <= 0 || x+w > _width || y+h > _height) return;
  startWrite();
  setWindow(x, y, x+w-1, y+h-1);
  for (int count = w*h; count > 0; --count) {
    uint16_t pixel = *pixels++;
    busWrite(pixel >> 8);
    busWrite(pixel & 255);
  }
  endWrite();
}
