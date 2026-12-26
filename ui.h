// ui.h - the user interface (runs in loop() on core 1)
#pragma once
#include <Arduino.h>

void uiBegin();
void uiShowClimate(bool wakingTouch);  // consume a wake-up touch until released
void uiLoop();
uint32_t uiLastTouch();
