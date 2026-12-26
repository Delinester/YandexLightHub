#pragma once
constexpr int DHT11 = 11;
inline float temperature = 24, humidity = 56;
struct DHT {
  DHT(int, int) {}
  void begin() {}
  float readTemperature() { return temperature; }
  float readHumidity() { return humidity; }
};
