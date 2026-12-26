// presence.h - "is someone near?" using an HC-SR04 ultrasonic sensor
//
// The echo pulse is timed by an interrupt, so presenceUpdate() never
// blocks the UI. Wiring: see pins.h.
#pragma once
#include <Arduino.h>

void presenceBegin();
void presenceUpdate();        // call often while awake: pings every 100 ms
int  presenceMeasure();       // one blocking measurement (~12 ms), for standby. cm or -1
int  presenceDistanceCm();    // last distance in cm, -1 = nothing within range
bool presenceNear();          // 2 readings in a row closer than WAKE_DISTANCE_CM
bool presenceSensorAnswers(); // false if the sensor never produced an echo (wiring?)
