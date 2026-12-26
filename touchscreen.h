// touchscreen.h - 4-wire resistive touch that shares pins with the display
#pragma once
#include <Arduino.h>

void touchInit();                        // ADC setup + saved calibration
int  touchRaw(int &rx, int &ry);         // raw 12-bit readings, returns pressure (0 = no touch)
bool touchPoint(int &x, int &y);         // screen coordinates, false when not touched
void touchWaitRelease();
void touchCalibrate();                   // 3-tap calibration screen, saved to flash
