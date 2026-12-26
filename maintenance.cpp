#include "maintenance.h"
#include <ArduinoOTA.h>
#include <WiFi.h>
#include <esp_ota_ops.h>
#include <esp_random.h>
#include <esp_system.h>
#include "model.h"
#include "presence.h"
#include "services.h"
#include "tft_parallel.h"
#include "touchscreen.h"
#include "widgets.h"
#include "yandex_api.h"

namespace {
enum Page { INFO, RESTART, OTA, MESSAGE };
Page page = INFO;
uint32_t opened, refreshed;
int lastX, lastY, progress, failure;
char lines[7][56];

void heading(const char *title) {
  tft.fillScreen(C_BG);
  textIn(0, 0, 68, 36, "< Back", F_BOLD, C_ACCENT);
  textIn(73, 0, 239, 36, title, F_BOLD, C_TEXT, 2);
}

void button(int x, int y, int w, const char *label, uint16_t bg = C_CARDSEL) {
  tft.fillRoundRect(x, y, w, 40, 8, bg);
  textIn(x, y, w, 40, label, F_BOLD, C_TEXT);
}

void message(const char *title, const char *detail) {
  page = MESSAGE;
  heading("Maintenance");
  textIn(0, 78, 320, 34, title, F_BOLD, C_ACCENT);
  textIn(0, 114, 320, 34, detail, F_REG, C_TEXT);
}

void endOTA() {
  ArduinoOTA.end();
  page = INFO;
}

void startOTA() {
  TimerState state = timerState();
  if (state == TimerState::Counting || state == TimerState::Waiting || state == TimerState::Sending)
    return message("Timer active", "Finish or cancel it first");
  if (WiFi.status() != WL_CONNECTED)
    return message("Wi-Fi offline", "Reconnect and try again");
  if (esp_ota_get_app_partition_count() < 2 || !esp_ota_get_next_update_partition(nullptr))
    return message("USB update required", "Select Minimal SPIFFS with OTA");

  char pass[7];
  snprintf(pass, sizeof pass, "%03lu%03lu", (unsigned long)(esp_random() % 1000),
           (unsigned long)(esp_random() % 1000));
  ArduinoOTA.setHostname("light-hub");
  ArduinoOTA.setPassword(pass);
  failure = -1;
  progress = -1;
  ArduinoOTA.onStart([] {
    tft.fillScreen(C_BG);
    textIn(0, 50, 320, 35, "Updating firmware", F_TITLE, C_TEXT);
    textIn(0, 158, 320, 32, "Keep power connected", F_REG, C_ACCENT);
  });
  ArduinoOTA.onProgress([](unsigned int done, unsigned int total) {
    if (!total) return;
    int percent = (uint64_t)done * 100 / total;
    if (progress == percent) return;
    progress = percent;
    tft.fillRoundRect(20, 108, 280, 16, 6, C_CARD);
    tft.fillRect(20, 108, 280 * percent / 100, 16, C_GREEN);
  });
  ArduinoOTA.onError([](ota_error_t e) { failure = e; });
  ArduinoOTA.onEnd([] {
    tft.fillScreen(C_BG);
    textIn(0, 92, 320, 42, "Done. Restarting...", F_BOLD, C_GREEN);
  });
  ArduinoOTA.begin();
  page = OTA;
  opened = uptimeSeconds();
  refreshed = millis() - 1000;
  heading("Wi-Fi firmware update");
  textIn(0, 38, 320, 24, "light-hub.local", F_BOLD, C_TEXT);
  textIn(0, 63, 320, 24, WiFi.localIP().toString().c_str(), F_REG, C_DIM);
  tft.fillRoundRect(12, 95, 296, 74, 10, C_CARD);
  textIn(12, 99, 296, 25, "Session password", F_REG, C_TEXT);
  textIn(12, 123, 296, 38, pass, F_TITLE, C_ACCENT);
  textIn(0, 208, 320, 22, "Use Arduino IDE on a trusted LAN", F_REG, C_DIM);
}

const char *resetName() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "Power on";
    case ESP_RST_SW: return "Software";
    case ESP_RST_PANIC: return "Crash";
    case ESP_RST_BROWNOUT: return "Brownout";
    case ESP_RST_WDT: case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: return "Watchdog";
    case ESP_RST_DEEPSLEEP: return "Sleep";
    case ESP_RST_EXT: return "External";
    default: return "Other";
  }
}

void row(int i, const char *text) {
  if (!strcmp(lines[i], text)) return;
  strlcpy(lines[i], text, sizeof lines[i]);
  int y = 36 + i * 22;
  uint16_t bg = i % 2 ? C_BG : C_CARD;
  tft.fillRect(4, y, 312, 22, bg);
  textIn(9, y, 302, 22, text, F_REG, C_TEXT, 0);
}

void drawInfo() {
  char buf[56];
  if (WiFi.status() == WL_CONNECTED)
    snprintf(buf, sizeof buf, "%s    %d dBm", WiFi.localIP().toString().c_str(), (int)WiFi.RSSI());
  else strcpy(buf, "Wi-Fi offline");
  row(0, buf);
  uint32_t up = uptimeSeconds();
  snprintf(buf, sizeof buf, "Up %lud %02u:%02u    Free %u KB", (unsigned long)(up/86400),
           (unsigned)(up/3600%24), (unsigned)(up/60%60), (unsigned)(ESP.getFreeHeap()/1024));
  row(1, buf);
  snprintf(buf, sizeof buf, "Reset  %s     NTP  %s", resetName(), clockSynced() ? "OK" : "waiting");
  row(2, buf);
  int cm = presenceDistanceCm();
  if (cm > 0) snprintf(buf, sizeof buf, "Ultrasonic   %d cm", cm);
  else strcpy(buf, presenceSensorAnswers() ? "Ultrasonic   Out of range" : "Ultrasonic   No echo");
  row(3, buf);
  snprintf(buf, sizeof buf, "Touch   X %d     Y %d", lastX, lastY);
  row(4, buf);
  const char *dht = sensorState == SensorState::Live ? "OK" : sensorState == SensorState::Failed ? "Error" : "...";
  snprintf(buf, sizeof buf, "DHT11  %s     Storage  %s", dht, history.saved() ? "OK" : "Error");
  row(5, buf);
  Bulb bulbsNow[MAX_BULBS];
  int count = snapshot(bulbsNow), online = 0;
  for (int i = 0; i < count; ++i) online += bulbsNow[i].online;
  char latency[18] = "--";
  int ms = apiLatencyMs();
  if (ms >= 0) snprintf(latency, sizeof latency, "%d ms", ms);
  snprintf(buf, sizeof buf, "Bulbs  %d/%d     API  %s", online, count, latency);
  row(6, buf);
}
}  // namespace

bool maintenanceActive() { return page == OTA; }

void maintenanceShow() {
  page = INFO;
  heading("Diagnostics");
  memset(lines, 0, sizeof lines);
  drawInfo();
  button(4, 195, 100, "Calibrate");
  button(110, 195, 100, "OTA");
  button(216, 195, 100, "Restart");
  refreshed = millis();
}

void maintenanceTouch(int x, int y) { lastX = x; lastY = y; }

bool maintenancePress(int x, int y) {
  if (x < 78 && y < 38) {
    if (page == INFO) return true;
    if (page == OTA) endOTA();
    maintenanceShow();
  } else if (page == RESTART && y >= 132 && y < 172 && x >= 60 && x < 260) {
    ESP.restart();
  } else if (page == INFO && y >= 195) {
    if (x < 107) {
      touchWaitRelease();
      touchCalibrate();
      maintenanceShow();
    } else if (x < 213) startOTA();
    else {
      page = RESTART;
      heading("Restart");
      textIn(0, 76, 320, 28, "Restart now? Timers will stop.", F_REG, C_TEXT);
      button(60, 132, 200, "Restart hub", C_RED);
    }
  }
  return false;
}

void maintenanceUpdate() {
  if (page == OTA) {
    uint32_t age = uptimeSeconds() - opened;
    if (age >= OTA_WINDOW_S || WiFi.status() != WL_CONNECTED) {
      endOTA();
      return message("Update mode closed", "Timeout or Wi-Fi disconnected");
    }
    ArduinoOTA.handle();
    if (failure >= 0) {
      endOTA();
      return message(failure == OTA_AUTH_ERROR ? "Wrong password" : "Update failed", "Open OTA again to retry");
    }
    if (millis() - refreshed >= 1000) {
      refreshed = millis();
      char buf[36];
      snprintf(buf, sizeof buf, "Closes in %u seconds", (unsigned)(OTA_WINDOW_S - age));
      tft.fillRect(0, 175, 320, 28, C_BG);
      textIn(0, 175, 320, 28, buf, F_REG, C_TEXT);
    }
  } else if (page == INFO && millis() - refreshed >= 350) {
    refreshed = millis();
    drawInfo();
  }
}
