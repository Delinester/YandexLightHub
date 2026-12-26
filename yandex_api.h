// yandex_api.h - Wi-Fi + Yandex Smart Home API (runs as a task on core 0)
//
// The task connects to Wi-Fi, loads your lights (model.h: bulbs[]),
// executes commands from cmdQueue and re-reads the bulb states regularly.
#pragma once

void netStart();                     // start the network task
void netSetStandby(bool standby);    // true: finish work, switch Wi-Fi off; false: reconnect
bool netIsAsleep();                  // true once Wi-Fi is off for standby

int apiLatencyMs();  // most recent completed HTTP response, -1 until available
