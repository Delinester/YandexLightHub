// standby.h - power saving: sleep when nobody is around, wake when someone comes near
//
// Awake:   the locator LED stays off. The sensor is checked every 100 ms.
//          Someone within WAKE_DISTANCE_CM
//          or a touch counts as activity.
// Standby: after STANDBY_DELAY_S without activity: screen black (or powered
//          off, see pins.h), Wi-Fi off, and the ESP32 light-sleeps between
//          sensor checks and locator flashes. Proximity wakes the hub
//          to the climate screen. Touch wake needs a powered display.
#pragma once
#include <Arduino.h>

void standbyBegin();
void standbyUpdate();     // call every loop while the UI runs; blocks while in standby
