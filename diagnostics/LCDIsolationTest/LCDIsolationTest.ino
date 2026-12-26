/*
  LCDIsolationTest for the ESP32-WROOM hub with GPIO16 switched TFT supply.
  Upload alone over USB in place of the current sketch. Serial 115200 baud.
  Start with 5-10 minutes of static bars. Then send G to compare active writes.
  On white, try O, then I, then P separately. Watch the glass after each.
  No screen readback. Serial output confirms ESP activity only.
  P releases the signal pins before switching off power, as in the hub driver.
*/
#include <Arduino.h>
#include <esp_system.h>
#include <ctype.h>

namespace wiring {
constexpr uint8_t dataPins[] = {26,25,19,18,5,21,22,23};
constexpr uint8_t cs=4, rst=13, dc=32, wr=33, rd=2, power=16;
}
using namespace wiring;
static int marker;
static bool moving;
static uint32_t lastStep, lastReport;

static void outputHigh(uint8_t pin) {
  pinMode(pin, OUTPUT);
  digitalWrite(pin, HIGH);
}
static void dataMode(uint8_t dir) {
  for (uint8_t pin : dataPins) pinMode(pin, dir);
}
static void writeByte(uint8_t val) {
  for (int i=0; i<8; ++i) digitalWrite(dataPins[i], (val >> i) & 1);
  digitalWrite(wr, LOW);
  delayMicroseconds(1);
  digitalWrite(wr, HIGH);
}
static void commandByte(uint8_t cmd) {
  digitalWrite(dc, LOW);
  writeByte(cmd);
  digitalWrite(dc, HIGH);
}
static void regWrite(uint8_t cmd, int value=-1) {
  digitalWrite(cs, LOW);
  commandByte(cmd);
  if (value >= 0) writeByte(value);
  digitalWrite(cs, HIGH);
}
static void busIdle() {
  outputHigh(cs);
  outputHigh(rd);
  outputHigh(wr);
  outputHigh(dc);
  outputHigh(rst);
  dataMode(OUTPUT);
}

static void fillBox(int x, int y, int width, int height, uint16_t color) {
  digitalWrite(cs, LOW);
  commandByte(0x2A);
  writeByte(x >> 8); writeByte(x);
  int end = x + width - 1;
  writeByte(end >> 8); writeByte(end);
  commandByte(0x2B);
  writeByte(y >> 8); writeByte(y);
  end = y + height - 1;
  writeByte(end >> 8); writeByte(end);
  commandByte(0x2C);
  for (int j=0; j<height; ++j) {
    for (int i=0; i<width; ++i) {
      writeByte(color >> 8);
      writeByte(color & 255);
    }
  }
  digitalWrite(cs, HIGH);
}
static void drawBars() {
  static const uint16_t colors[] = {0xF800,0x07E0,0x001F,0xFFE0,0x07FF,0xF81F,0xFFFF,0};
  for (int i=0;i<8;++i) {
    fillBox(i*40,0,40,210,colors[i]);
    delay(1);
  }
  fillBox(0,210,320,30,0);
  marker=0;
}
static void initDisplay() {
  busIdle();
  digitalWrite(rst,LOW); delay(20);
  digitalWrite(rst,HIGH); delay(150);
  regWrite(0x01); delay(150);
  regWrite(0x11); delay(120);
  regWrite(0x3A,0x55);
  regWrite(0x36,0x28);  // same landscape orientation as the hub
  drawBars();
  regWrite(0x29); delay(20);
}

static void cycleDisplayPower() {
  dataMode(INPUT);
  pinMode(cs, INPUT);
  pinMode(dc, INPUT);
  pinMode(wr, INPUT);
  pinMode(rd, INPUT);
  pinMode(rst, INPUT);
  digitalWrite(power, LOW);
  delay(2000);
  digitalWrite(power, HIGH);
  delay(150);
}

static void help() {
  Serial.println("G moving marker | F freeze without writing | O display ON only");
  Serial.println("I reset + static bars | P switch TFT off for 2 s + I | ? help");
}

static void processKey(int key) {
  switch (toupper(key)) {
    case 'G':
      lastStep = millis();
      moving = true;
      Serial.println("Marker enabled. No reset.");
      break;
    case 'F':
      moving = false;
      Serial.println("Frozen. No LCD writes.");
      break;
    case 'O':
      moving = false;
      regWrite(0x29);
      Serial.println("Sent DISPLAY ON only. No redraw.");
      break;
    case 'I':
    case 'P':
      moving = false;
      if (toupper(key) == 'P') {
        Serial.println("Switching TFT power off for 2 seconds. Check backlight.");
        cycleDisplayPower();
      }
      Serial.println("Resetting TFT and drawing static bars.");
      initDisplay();
      Serial.println("Sequence sent. Bus idle.");
      break;
    case '?': help(); break;
  }
}

void setup() {
  Serial.begin(115200);
  outputHigh(power);
  delay(100);
  Serial.printf("\nBOOT | ESP reset reason %d%s\n",(int)esp_reset_reason(),
                esp_reset_reason()==ESP_RST_BROWNOUT?" (BROWNOUT)":"");
  help();
  processKey('I');
}

void loop() {
  while (Serial.available()) processKey(Serial.read());
  uint32_t now = millis();
  if (moving && now - lastStep >= 60) {
    lastStep = now;
    fillBox(marker,215,16,20,0);
    marker = (marker + 16) % 320;
    fillBox(marker,215,16,20,0xFFFF);
  }
  if (now - lastReport >= 1000) {
    lastReport = now;
    Serial.printf("[%lu ms] ESP running | %s | no readback\n",
                  (unsigned long)now, moving ? "MOVING" : "STATIC, no writes");
  }
  delay(1);
}
