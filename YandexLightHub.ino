/*
  =====================================================================
   Yandex Light Hub - ESP32 + 2.4" ILI9341 parallel TFT (320x240) + touch
  =====================================================================
  Controls up to 5 Yandex Smart Home lights through the official API.
  Goes to standby when nobody is near and wakes up when someone comes
  within WAKE_DISTANCE_CM (HC-SR04 ultrasonic sensor).
  Startup and wake show the dashboard. Tap the bottom bar for lights.
  For touch calibration hold the screen at power-up until prompted to release.

  Copy config.example.h to config.h for Wi-Fi, token, bulb IDs and standby.
  Check pins.h for wiring.
  Libraries: "Adafruit GFX Library", "ArduinoJson" 7.x,
             "DHT sensor library" (Adafruit) and their dependencies.
  Board: ESP32 Dev Module, Partition Scheme: "Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS)".

  Modules
    config.h / pins.h       settings and wiring
    tft_parallel.*          display driver (8-bit parallel ILI9341)
    touchscreen.*           resistive touch + calibration
    widgets.*, theme.h      fonts, text, switches, colours
    model.*                 bulbs, scenes, state shared by both cores
    yandex_api.*            Wi-Fi + Yandex Smart Home API task (core 0)
    ui.*, climate.*         dashboard, history, timers and lighting controls
    room.*, fixture.h       furnished room and five fixed chandelier sockets
    history.*, services.*   climate journal, NTP and timer scheduling
    maintenance.*           hardware diagnostics and authenticated ArduinoOTA
    presence.*              ultrasonic distance sensor
    standby.*               sleep / wake logic
    translit.*, color_util.* name transliteration, colour maths
*/
#include "config.h"
#include "model.h"
#include "tft_parallel.h"
#include "touchscreen.h"
#include "yandex_api.h"
#include "ui.h"
#include "standby.h"

void setup() {
  standbyBegin();   // drive the locator LED off before display initialization
  Serial.begin(115200);
  modelInit();
  tft.begin();
  tft.setRotation(SCREEN_ROTATION);
  touchInit();
  uiBegin();
  netStart();       // Wi-Fi + Yandex connect behind the climate screen
}

void loop() {
  uiLoop();
  standbyUpdate();  // keep monitoring presence even while Wi-Fi connects
  delay(2);
}
