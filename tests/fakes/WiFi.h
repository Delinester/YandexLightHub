#pragma once
constexpr int WL_CONNECTED = 3;
inline struct Radio {
  bool online = false;
  int status() { return online ? WL_CONNECTED : 0; }
} WiFi;
