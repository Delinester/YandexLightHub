// =====================================================================
//  pins.h - wiring between the ESP32 and the hardware
// =====================================================================
#pragma once

// ------------- 2.4" ILI9341 8-bit parallel shield -------------
#define PIN_D0   26
#define PIN_D1   25
#define PIN_D2   19
#define PIN_D3   18
#define PIN_D4    5
#define PIN_D5   21
#define PIN_D6   22
#define PIN_D7   23
#define PIN_CS    4
#define PIN_RST  13
#define PIN_DC   32   // shield pin LCD_RS
#define PIN_WR   33
#define PIN_RD    2
#define PIN_LED 15
#define LED_ON_LEVEL HIGH       // change to LOW for an active-low indicator
#define TEMPERATURE_PIN 14

// The resistive touch film shares 4 pins with the display
#define TS_XP PIN_D7  // 23
#define TS_XM PIN_WR  // 33 (analog, ADC1 - works with Wi-Fi on)
#define TS_YP PIN_DC  // 32 (analog, ADC1 - works with Wi-Fi on)
#define TS_YM PIN_D6  // 22

// ------------- Ultrasonic distance sensor (HC-SR04) -------------
// VCC -> 5V (VIN), GND -> GND, TRIG -> GPIO 27,
// ECHO -> voltage divider -> GPIO 34:  ECHO --1k-- GPIO34 --2k-- GND
// (the HC-SR04 outputs 5 V on ECHO; the ESP32 only tolerates 3.3 V).
// With a 3.3 V sensor (HC-SR04P, RCWL-1601) the divider is not needed.
#define PIN_US_TRIG  27
#define PIN_US_ECHO  34   // input-only pin, fine for ECHO

// ------------- Optional: switch the display's power -------------
// Most 2.4" shields have no backlight control, so in standby the screen
// is only painted black and the backlight keeps using power. To really
// switch it off, feed the shield through a transistor and set the pin here:
//   shield on 3.3 V: P-MOSFET (AO3401/Si2301) - source to 3V3, drain to the
//   shield's 3V3 pin, gate to the GPIO, 10k from gate to source.
//   Then DISPLAY_POWER_ON is LOW.
#define PIN_DISPLAY_POWER  16     // -1 = not used
#define DISPLAY_POWER_ON   HIGH    // level that powers the display

static_assert(PIN_WR >= 32 && PIN_DC >= 32, "Driver expects LCD_WR and LCD_RS on GPIO 32/33");
static_assert(PIN_CS < 32, "Driver expects LCD_CS below GPIO 32");
