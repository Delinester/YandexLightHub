// tft_parallel.h - ILI9341 on an 8-bit parallel bus, driven through the
// ESP32 GPIO set/clear registers. Drawing comes from Adafruit_GFX.
#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>

class ParallelTFT : public Adafruit_GFX {
 public:
  ParallelTFT() : Adafruit_GFX(240, 320) {}

  void begin();                 // reset + init (screen black, rotation 0 - set it after)
  void restorePins();           // give pins back to the display after a touch read
  bool hasPowerSwitch() const;  // true if PIN_DISPLAY_POWER is wired
  void powerOff();              // standby: cut the display's power (needs the switch)
  void powerOn();               // power back up and re-initialise

  // Adafruit_GFX hooks
  void setRotation(uint8_t r) override;
  void startWrite() override;
  void endWrite() override;
  void writePixel(int16_t x, int16_t y, uint16_t c) override;
  void writeFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) override;
  void writeFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) override;
  void writeFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) override;
  void drawPixel(int16_t x, int16_t y, uint16_t c) override;
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) override;
  void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) override;
  void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) override;
  void fillScreen(uint16_t c) override;
  // Contiguous, row-major RGB565 pixels in flash or RAM.
  void blit(int x, int y, int w, int h, const uint16_t *pixels);

 private:
  uint8_t depth = 0;            // nested startWrite() calls
  void command(uint8_t c);
  void setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
  void pushColor(uint16_t c, uint32_t n);
};

extern ParallelTFT tft;
