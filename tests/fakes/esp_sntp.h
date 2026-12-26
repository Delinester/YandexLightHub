#pragma once
#include <ctime>
inline void (*onSync)(timeval*);
inline void esp_sntp_set_time_sync_notification_cb(void (*callback)(timeval*)) { onSync = callback; }
inline unsigned configs = 0;
inline void configTzTime(const char *, const char *, const char *) { ++configs; }
