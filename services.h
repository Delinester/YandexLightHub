#pragma once
#include "history.h"

enum class TimerState : uint8_t { Idle, Counting, Waiting, Sending, Done, Failed };
TimerState timerState();
void startTimer(unsigned minutes);
bool cancelTimer();
uint32_t timerSeconds();
bool timerClaim();             // network task only
void timerComplete(bool ok);   // network task only

void servicesBegin();
void servicesTick(bool dashboard, bool standby);
bool servicesNeedRadio();
time_t hubTime();              // 0 until there is a usable clock
uint32_t uptimeSeconds();
bool clockSynced();

enum class SensorState { Starting, Live, Failed };
extern SensorState sensorState;
extern Sample reading;
extern uint32_t sampleTime;
