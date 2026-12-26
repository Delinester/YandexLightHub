/*
  LCDWireTest - standalone ESP32-WROOM / 8-bit ILI9341 cable diagnostic.
  Upload this sketch alone by USB. Open Serial Monitor at 115200, Newline.
  It replaces the hub application. Upload YandexLightHub again when done.
  No libraries other than the Arduino ESP32 core. No Wi-Fi, sleep or touch UI.

  Default V keeps display power ON and RD HIGH. The colored bars and moving
  marker exercise writes. A white screen alone cannot identify a data bit.
  I = reset and redraw. T = check both resistive touch pairs, finger off glass.
  READ3V3 = optional continuous LCD register echo. Use ONLY after confirming
  the shield returns 3.3 V logic to the ESP32. The shield supply is 5 V.
  A 5 V data output can damage the ESP32. Do not assume readback is safe.

  Exact-wire check (no LCD readback required):
  Power OFF before attaching or moving the test lead. The safest option is
  to unplug the TFT and probe the cable's free end. If testing in circuit
  use only verified 3.3 V signal pads on the LCD side of the connector.
  Wire one signal through a 4.7k series resistor to a spare GPIO17 input.
  The resistor limits current, it is NOT a 5 V level shifter. Never connect
  GPIO17 to VCC, VIN, GND, backlight, transistor or ultrasonic echo.
  Send P3 for LCD_D3, etc. Do not touch the glass during testing.
  A good connection follows both HIGH and LOW. Flex one insulated wire at a
  time. A failed probe test can also mean poor contact of the test lead.
  Without GPIO17, use M3 etc for a slow square wave and a DC voltmeter at
  the LCD pad relative to ESP32 ground. No ohms/continuity on a live circuit.
  PR / MR (RD) are disabled unless the TFT is unplugged and the longer
  command PR-DETACHED / MR-DETACHED is used. PT / MT repeatedly reset LCD.
  Probe/meter modes intentionally stop drawing. I restarts the display.
*/
#include <Arduino.h>
#include <esp_system.h>
#include <string.h>
#include <ctype.h>

namespace wiring {
constexpr uint8_t dataPins[] = {26,25,19,18,5,21,22,23};
constexpr uint8_t cs=4, rst=13, dc=32, wr=33, rd=2, power=16, probe=17;
}
using namespace wiring;
static const char *const labels[] = {
  "LCD_D0 (D8)", "LCD_D1 (D9)", "LCD_D2 (D2)", "LCD_D3 (D3)",
  "LCD_D4 (D4)", "LCD_D5 (D5)", "LCD_D6 (D6)", "LCD_D7 (D7)",
  "LCD_CS (A3)", "LCD_WR (A1)", "LCD_RS/DC (A2)", "LCD_RST (A4)", "LCD_RD (A0)"
};
static const char *const keys = "01234567CWSTR";
static const uint8_t controlPins[] = {cs,wr,dc,rst,rd};
static uint8_t pinFor(int k) { return k<8 ? dataPins[k] : controlPins[k-8]; }

enum Mode { VISUAL, PAIRS, ECHO_TEST, PROBE, METER };
static Mode mode = VISUAL;
static int selected;
static uint32_t cycles, bad, lastReport, lastStep;
static uint32_t lowMiss[8], highMiss[8]; // expected LOW or HIGH, respectively
static uint32_t perfect, badState;
static uint8_t lastMask, prevFault;
static bool meterHigh, everPassed;
static int marker;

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

// Only reachable from the explicit READ3V3 mode. Release every data line
// before asserting RD, then deassert RD and CS before taking back the bus.
static uint8_t readByte() {
  digitalWrite(rd, LOW);
  delayMicroseconds(4);
  uint8_t b=0;
  for (int i=0;i<8;++i) b |= digitalRead(dataPins[i]) << i;
  digitalWrite(rd, HIGH);
  delayMicroseconds(3);
  return b;
}
static uint32_t regRead(uint8_t cmd, int bytes=1) {
  digitalWrite(cs,LOW);
  commandByte(cmd);
  dataMode(INPUT);
  readByte();  // dummy transfer
  uint32_t v=0;
  while (bytes-- > 0) v = (v<<8) | readByte();
  digitalWrite(cs,HIGH);
  delayMicroseconds(2);
  dataMode(OUTPUT);
  return v;
}

static void resetCounts() {
  cycles=bad=badState=perfect=0;
  lastMask=prevFault=0;
  everPassed=false;
  memset(lowMiss,0,sizeof lowMiss);
  memset(highMiss,0,sizeof highMiss);
  lastReport=millis();
}
static void echoStep() {
  // The 8-bit brightness register, unlike pixel RAM, exercises D0 and D1
  // as well. Leave backlight control disabled. Test both polarities.
  static const uint8_t patterns[] = {
    0x00,0xFF,0x55,0xAA,0x01,0xFE,0x02,0xFD,0x04,0xFB,0x08,0xF7,
    0x10,0xEF,0x20,0xDF,0x40,0xBF,0x80,0x7F
  };
  uint8_t mask=0, firstSent=0, firstRead=0;
  for (uint8_t expected : patterns) {
    regWrite(0x51,expected);
    uint8_t got=regRead(0x52);
    uint8_t diff=expected^got;
    if (diff && !mask) { firstSent=expected; firstRead=got; }
    mask |= diff;
    for (int i=0;i<8;++i) {
      if (!(diff & (1<<i))) continue;
      if (expected & (1<<i)) ++highMiss[i];
      else ++lowMiss[i];
    }
  }
  ++cycles;
  if (mask) ++bad;
  else { ++perfect; everPassed=true; }
  if (mask && mask!=prevFault && (!badState || millis()-badState>=250)) {
    Serial.printf("[%lu ms] echo wrote %02X got %02X, sweep XOR mask %02X\n",
                  (unsigned long)millis(),firstSent,firstRead,mask);
    badState=millis();
  }
  prevFault=mask;
  lastMask |= mask;
}

static void reportEcho() {
  uint8_t pm=regRead(0x0A), mad=regRead(0x0B), fmt=regRead(0x0C);
  Serial.printf("ECHO clean %lu/%lu, last interval mask %02X. Power=%02X orientation=%02X format=%02X\n",
                (unsigned long)perfect,(unsigned long)cycles,lastMask,pm,mad,fmt);
  if (!everPassed) {
    Serial.println("NO CLEAN BASELINE. Unsupported reads, wrong controller or wiring. Do not trust bit counts yet.");
  } else if ((pm&0x14)!=0x14 || mad!=0x28 || (fmt&0x77)!=0x55) {
    Serial.println("LCD state differs from setup. Check RST, switched power, GND or command path. I resets.");
  }
  if (lastMask && (lastMask & (lastMask-1))) {
    Serial.println("Several bits. Check CS, WR, RD, RS/DC, RST, GND and power. A bad command bit can do this too.");
  }
  for (int i=0;i<8;++i) if (lowMiss[i] || highMiss[i]) {
    Serial.printf("  %s GPIO%u  sent 0 read 1: %lu   sent 1 read 0: %lu%s\n",
       labels[i],dataPins[i],(unsigned long)lowMiss[i],(unsigned long)highMiss[i],
       (everPassed && lastMask==(1<<i)) ? "  <-- suspect, confirm at header" : "");
  }
  lastMask=0;
}

// On this resistive shield X is D7--WR and Y is D6--RS. Use the known
// resistance of each film as a return path. CS and RD stay inactive.
static uint8_t pairTest(int index, uint8_t sense) {
  uint8_t drive=dataPins[index];
  digitalWrite(drive,LOW);
  pinMode(sense,INPUT_PULLUP);
  delayMicroseconds(100);
  bool missedLow=digitalRead(sense);
  digitalWrite(drive,HIGH);
  pinMode(sense,INPUT_PULLDOWN);
  delayMicroseconds(100);
  bool missedHigh=!digitalRead(sense);
  outputHigh(sense);
  return missedLow | (missedHigh<<1);
}
static void pairStep() {
  uint8_t x=pairTest(7,wr), y=pairTest(6,dc);
  ++cycles;
  if (x) ++lowMiss[0];
  if (y) ++lowMiss[1];
  if (!x && !y) everPassed=true;
  uint8_t fault=x|(y<<2);
  if (fault && fault!=prevFault && (!badState || millis()-badState>=250)) {
    Serial.printf("[%lu ms] %s%s\n",(unsigned long)millis(),
      x?"X pair D7/WR failed  ":"",y?"Y pair D6/RS failed":"");
    badState=millis();
  }
  prevFault=fault;
}

static void probeStep() {
  int pin=pinFor(selected);
  digitalWrite(pin, LOW);
  delayMicroseconds(150);
  bool wrongLow=digitalRead(probe);
  digitalWrite(pin,HIGH);
  delayMicroseconds(150);
  bool wrongHigh=!digitalRead(probe);
  ++cycles;
  if (wrongLow) ++lowMiss[0];
  if (wrongHigh) ++highMiss[0];
  if (wrongLow || wrongHigh) {
    ++bad;
    if (!prevFault && (!badState || millis()-badState>=250)) {
      Serial.printf("[%lu ms] %s GPIO%d failed %s%s\n",(unsigned long)millis(),labels[selected],pin,
                    wrongLow?"LOW ":"",wrongHigh?"HIGH":"");
      badState=millis();
    }
  }
  prevFault=wrongLow||wrongHigh;
}

static void help() {
  Serial.println("\nLCDWireTest | 115200 baud | send one command per line (Newline)");
  Serial.println("I or V   initialize and show color bars with moving marker (write only)");
  Serial.println("T        touch film pair checks. Keep fingers OFF glass.");
  Serial.println("Z        clear counters and start a fresh baseline");
  Serial.println("READ3V3  LCD echo ONLY if shield returns 3.3V logic. Never read a 5V bus!");
  Serial.println("P<key>   cable end -> 4.7k series -> spare GPIO17. 3.3V signals ONLY.");
  Serial.println("M<key>   slow toggle for a DC voltmeter. No jumper needed.");
  Serial.println("Probe/meter keys:");
  for (int i=0;i<13;++i)
    Serial.printf("  %c  %-16s GPIO%u%s\n",keys[i],labels[i],pinFor(i),i==12?" [PR-DETACHED or MR-DETACHED only]":"");
  Serial.println("Do not connect/disconnect leads under power. GPIO16 holds LCD supply on.");
  Serial.println("Probe/meter stops drawing. PT/MT toggles reset. I returns to bars. ? = help.");
}

static void startVisual() {
  mode=VISUAL;
  Serial.println("VISUAL: red green blue yellow cyan magenta white black. Moving white marker below.");
  Serial.println("If it turns white, note time and backlight, stop moving, then send I.");
  initDisplay();
  resetCounts();
  lastStep=millis();
}
static void handleCommand(const char *cmd) {
  if (!strcmp(cmd,"?")) { help(); return; }
  if (!strcmp(cmd,"Z")) { resetCounts(); Serial.println("Counters cleared."); return; }
  if (!strcmp(cmd,"V") || !strcmp(cmd,"I")) { startVisual(); return; }
  if (!strcmp(cmd,"T")) {
    busIdle();
    mode=PAIRS;
    resetCounts();
    Serial.println("PAIRS: keep fingers off. First check for clean passes with wires stationary.");
    return;
  }
  if (!strcmp(cmd,"READ3V3")) {
    busIdle();
    mode=ECHO_TEST;
    resetCounts();
    // Do not reset the controller here. Preserve evidence of a power/reset event.
    Serial.printf("ECHO: ID4=%06lX (ILI9341 usually ends 9341). Start with good wiring.\n",
                  (unsigned long)regRead(0xD3,3));
    return;
  }
  if ((cmd[0]=='P'||cmd[0]=='M') && cmd[1]) {
    const char *key=strchr(keys,cmd[1]);
    if (key && ((cmd[1]!='R' && !cmd[2]) || !strcmp(cmd+1,"R-DETACHED"))) {
      selected=key-keys;
      busIdle();
      mode=cmd[0]=='P' ? PROBE : METER;
      if (mode==PROBE) pinMode(probe,INPUT_PULLDOWN);
      meterHigh=true;
      digitalWrite(pinFor(selected),HIGH);
      resetCounts();
      lastStep=millis();
      Serial.printf("%s %s GPIO%u. %s\n", mode==PROBE?"PROBE":"METER",labels[selected],
                    pinFor(selected),mode==PROBE?"Sense GPIO17 through 4.7k.":"HIGH now, changes every 2 s.");
      return;
    }
  }
  Serial.println("Unknown or blocked command. ? for help. RD test requires unplugged TFT.");
}

static void pollSerial() {
  static char line[24];
  static size_t used=0;
  static bool overflow=false;
  while (Serial.available()) {
    int ch=Serial.read();
    if (ch=='\n' || ch=='\r') {
      line[used]=0;
      if (overflow) Serial.println("Command too long.");
      else if (used) handleCommand(line);
      used=0;
      overflow=false;
    } else if (ch>=0 && !isspace(ch)) {
      if (used+1<sizeof line) line[used++]=toupper(ch);
      else overflow=true;
    }
  }
}

void setup() {
  Serial.begin(115200);
  outputHigh(power);
  delay(100);
  Serial.printf("\nBOOT | ESP reset reason %d%s\n",(int)esp_reset_reason(),
                esp_reset_reason()==ESP_RST_BROWNOUT?" (BROWNOUT)":"");
  help();
  startVisual();
}

void loop() {
  pollSerial();
  uint32_t now=millis();
  switch (mode) {
    case VISUAL:
      if (now-lastStep>=60) {
        lastStep=now;
        fillBox(marker,215,16,20,0);
        marker=(marker+16)%320;
        fillBox(marker,215,16,20,0xFFFF);
      }
      break;
    case PAIRS: pairStep(); break;
    case ECHO_TEST: echoStep(); break;
    case PROBE: probeStep(); break;
    case METER:
      if (now-lastStep>=2000) {
        lastStep=now;
        meterHigh=!meterHigh;
        digitalWrite(pinFor(selected),meterHigh);
        Serial.printf("%s GPIO%u -> %s\n",labels[selected],pinFor(selected),meterHigh?"HIGH":"LOW");
      }
      break;
  }
  now=millis();
  if (now-lastReport>=1000 && mode!=METER) {
    lastReport=now;
    Serial.printf("[%lu ms] ",(unsigned long)now);
    if (mode==VISUAL) Serial.println("ESP running, writing LCD. No readback.");
    if (mode==PAIRS) {
      Serial.printf("PAIRS %lu checks | D7/23 + WR/33 failures %lu | D6/22 + RS/32 failures %lu%s\n",
        (unsigned long)cycles,(unsigned long)lowMiss[0],(unsigned long)lowMiss[1],
        everPassed?"":" | no clean baseline, verify touch wiring");
    }
    if (mode==ECHO_TEST) reportEcho();
    if (mode==PROBE) {
      Serial.printf("%s GPIO%u | %lu failures / %lu | missed LOW %lu HIGH %lu%s\n",
        labels[selected],pinFor(selected),(unsigned long)bad,(unsigned long)cycles,
        (unsigned long)lowMiss[0],(unsigned long)highMiss[0],
        bad==cycles?" | no good samples: check probe and wire":"");
    }
  }
  delay(1);
}
