// =====================================================================
//  Copy to config.h before editing. Wiring is in pins.h.
// =====================================================================
#pragma once

// ---------------------------- Wi-Fi + Yandex --------------------------
#define WIFI_SSID "your-wifi-name"
#define WIFI_PASS "your-wifi-password"
#define YANDEX_TOKEN "your-yandex-oauth-token"
// How to get the token:
//  1. https://oauth.yandex.ru/client/new -> create an app, platform
//     "For API access or debugging", permissions "iot:view" and "iot:control".
//  2. Open in a browser logged in to the account with your bulbs:
//     https://oauth.yandex.ru/authorize?response_type=token&client_id=YOUR_CLIENT_ID
//  3. Paste the token shown above.

// IDs from list_bulbs.py, in the same positions as the room screen.
#define BULB_ID_A "bulb-a-id"
#define BULB_ID_B "bulb-b-id"
#define BULB_ID_C "bulb-c-id"
#define BULB_ID_D "bulb-d-id"
#define BULB_ID_E "bulb-e-id"

// ------------------------------- Screen -------------------------------
#define SCREEN_ROTATION 1       // 1 or 3 - use 3 if the picture is upside down
#define MAX_BULBS       5       // the Lights screen has room for 5 bulbs
#define REFRESH_MS      20000   // re-read bulb states from Yandex this often

// --------------------------- Touch calibration ------------------------
// Defaults for SCREEN_ROTATION 1. Hold the screen during power-up for
// two seconds, then release to recalibrate. The result is saved in flash.
#define CAL_SWAP  0
#define CAL_X0    3760          // raw reading at the left edge
#define CAL_X1     411          // raw reading at the right edge
#define CAL_Y0    3431          // raw reading at the top edge
#define CAL_Y1     465          // raw reading at the bottom edge
#define PRESS_MIN  250          // raise if ghost touches, lower if taps are missed

// -------------------------------- Standby -----------------------------
// POSIX timezone. UZT-5 is Tashkent, UTC+05:00.
#define HUB_TIMEZONE "UZT-5"
#define HUB_NTP_1 "pool.ntp.org"
#define HUB_NTP_2 "time.google.com"
#define OTA_WINDOW_S 300       // opened manually from Diagnostics

#define STANDBY_DELAY_S        10   // seconds with nobody near and no touch -> standby (0 = never)
#define WAKE_DISTANCE_CM      50   // someone closer than this wakes the hub / keeps it awake
#define STANDBY_PING_MS       300   // how often the sensor checks during standby
#define STANDBY_LED_INTERVAL_MS 2200  // time between flashes (0 disables them)
#define STANDBY_LED_PULSE_MS      200  // duration of each flash
#define STANDBY_LIGHT_SLEEP     1   // 1 = ESP32 light-sleeps between checks (lowest power)
#define STANDBY_WAKE_ON_TOUCH   1   // also wake when the screen is touched
#define SENSOR_DEBUG            0   // 1 = print measured distances to the Serial Monitor

// ---------------------------- Bulb names ------------------------------
// The display font is Latin-only, so Cyrillic names are transliterated
// ("Лампочка" -> "Lampochka"). Add entries here for your own labels.
// Left: the name exactly as in the Yandex app. Right: label on screen.
struct NameOverride { const char *yandexName; const char *label; };
static const NameOverride NAME_OVERRIDES[] = {
  // {"Лампочка в спальне", "Bedroom"},
  {nullptr, nullptr}
};
