// yandex_api.cpp - Wi-Fi and the Yandex Smart Home API, on its own task (core 0)
#include "yandex_api.h"
#include "services.h"
#include <atomic>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "config.h"
#include "model.h"
#include "fixture.h"
#include "color_util.h"

static const char *API_BASE = "https://api.iot.yandex.net/v1.0/";
static WiFiClientSecure tls;
static HTTPClient http;
static String authHeader;
static std::atomic<bool> standbyRequested{false};
static std::atomic<int> latency{-1};
int apiLatencyMs() { return latency.load(); }
static std::atomic<bool> wifiAsleep{false};

// Keep the last power reading if Yandex returns a null capability state.
// The return value describes this reply only, for the serial diagnostic.
static const char *parseDevice(JsonObjectConst dev, Bulb &b) {
  const char *power = "unknown";
  const char *st = dev["state"] | "online";
  b.online = strcmp(st, "offline") != 0;
  for (JsonObjectConst cap : dev["capabilities"].as<JsonArrayConst>()) {
    const char *type = cap["type"] | "";
    JsonObjectConst par = cap["parameters"].as<JsonObjectConst>();
    JsonObjectConst s = cap["state"].as<JsonObjectConst>();
    if (!strcmp(type, "devices.capabilities.on_off")) {
      if (s["value"].is<bool>()) {
        b.on = s["value"].as<bool>();
        power = b.on ? "on" : "off";
      }
    } else if (!strcmp(type, "devices.capabilities.range")) {
      const char *inst = par["instance"] | (s["instance"] | "");
      if (!strcmp(inst, "brightness")) {
        b.hasBright = true;
        b.bMin = par["range"]["min"] | 1;
        b.bMax = par["range"]["max"] | 100;
        if (!s.isNull()) b.bright = s["value"] | b.bright;
      }
    } else if (!strcmp(type, "devices.capabilities.color_setting")) {
      const char *cm = par["color_model"].as<const char *>();
      if (cm) { b.hasColor = true; b.rgbModel = !strcmp(cm, "rgb"); }
      if (!par["temperature_k"].isNull()) {
        b.hasTemp = true;
        b.tMin = par["temperature_k"]["min"] | 2700;
        b.tMax = par["temperature_k"]["max"] | 6500;
      }
      uint32_t mask = 0;
      for (JsonObjectConst sc : par["color_scene"]["scenes"].as<JsonArrayConst>()) {
        int i = sceneIndex(sc["id"] | "");
        if (i > 0) mask |= 1UL << i;
      }
      b.sceneMask = mask;
      if (!s.isNull()) {
        const char *inst = s["instance"] | "";
        if (!strcmp(inst, "hsv")) {
          b.mode = CM_HSV; b.hue = s["value"]["h"] | 0; b.sat = s["value"]["s"] | 100;
        } else if (!strcmp(inst, "rgb")) {
          b.mode = CM_HSV; rgbToHueSat(s["value"].as<uint32_t>(), b.hue, b.sat);
        } else if (!strcmp(inst, "temperature_k")) {
          b.mode = CM_TEMP; b.temp = s["value"] | 4500;
        } else if (!strcmp(inst, "scene")) {
          b.mode = CM_SCENE; b.scene = sceneIndex(s["value"] | "");
        }
      }
    }
  }
  if (!b.online) b.on = false;
  return b.online ? power : "-";
}

static void buildDeviceFilter(JsonDocument &f, bool wrapped) {
  JsonObject d = wrapped ? f["devices"][0].to<JsonObject>() : f.to<JsonObject>();
  d["id"] = true;
  if (wrapped) d["type"] = true;
  d["state"] = true;
  d["capabilities"][0]["type"] = true;
  d["capabilities"][0]["state"] = true;
  d["capabilities"][0]["parameters"] = true;
}

// GET or POST with one retry (keep-alive connections sometimes go stale)
static int apiCall(bool post, const String &path, const String &body, String &out) {
  for (int attempt = 0; attempt < 2; attempt++) {
    if (WiFi.status() != WL_CONNECTED) return -100;
    if (!http.begin(tls, String(API_BASE) + path)) { http.end(); continue; }
    http.addHeader("Authorization", authHeader);
    uint32_t started = millis();
    int code;
    if (post) { http.addHeader("Content-Type", "application/json"); code = http.POST(body); }
    else code = http.GET();
    if (code > 0) { out = http.getString(); latency.store(millis() - started); http.end(); return code; }
    http.end();
    tls.stop();
  }
  return -1;
}

static bool discoverBulbs() {
  setBoot(BOOT_LOADING, "Loading your lights from Yandex...");
  // Download the whole reply first. HTTPClient decodes chunked transfer
  // encoding itself, which parsing straight from the stream did not do.
  String payload;
  int code = apiCall(false, "user/info", "", payload);
  size_t len = payload.length();
  Serial.printf("user/info: HTTP %d, %u bytes, free heap %u, largest block %u\n",
                code, (unsigned)len, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());

  JsonDocument doc;
  DeserializationError err = DeserializationError::Ok;
  if (code == 200) {
    JsonDocument filter;
    buildDeviceFilter(filter, true);
    err = deserializeJson(doc, payload, DeserializationOption::Filter(filter),
                          DeserializationOption::NestingLimit(30));
    if (err) {
      Serial.printf("user/info JSON error: %s\n", err.c_str());
    }
  }
  payload = String();            // free the memory before going on

  char m[64];
  if (code == 401 || code == 403) {
    snprintf(m, sizeof m, "Token rejected (HTTP %d)", code);
    setBoot(BOOT_ERROR, m, "Check YANDEX_TOKEN. Retrying...");
    return false;
  }
  if (code != 200) {
    snprintf(m, sizeof m, "Yandex API error (%d)", code);
    setBoot(BOOT_ERROR, m, "Retrying in 10 s...");
    return false;
  }
  if (err) {
    snprintf(m, sizeof m, "Bad reply: %s (%u bytes)", err.c_str(), (unsigned)len);
    setBoot(BOOT_ERROR, m, "See Serial Monitor. Retrying...");
    return false;
  }
  if (!doc["devices"].is<JsonArrayConst>()) {
    snprintf(m, sizeof m, "Unexpected reply (%u bytes)", (unsigned)len);
    setBoot(BOOT_ERROR, m, "See Serial Monitor. Retrying...");
    return false;
  }

  static_assert(MAX_BULBS == SOCKET_COUNT, "One model slot per chandelier bulb");
  Bulb found[SOCKET_COUNT];
  for (int i = 0; i < SOCKET_COUNT; ++i) {
    found[i].online = false;
    snprintf(found[i].name, sizeof found[i].name, "Bulb %c", 'A' + i);
  }
  for (JsonObjectConst dev : doc["devices"].as<JsonArrayConst>()) {
    const char *type = dev["type"] | "";
    if (strncmp(type, "devices.types.light", sizeof("devices.types.light") - 1) != 0) continue;
    int slot = socketForId(dev["id"] | "");
    if (slot == NO_SOCKET) continue;
    Bulb &b = found[slot];
    strlcpy(b.id, sockets[slot].id, sizeof b.id);
    parseDevice(dev, b);
  }
  for (int i = 0; i < SOCKET_COUNT; ++i)
    Serial.printf("Bulb %c: %s in user/info\n", 'A' + i, found[i].id[0] ? "found" : "missing");
  LOCK();
  bulbCount = SOCKET_COUNT;
  for (int i = 0; i < SOCKET_COUNT; ++i) bulbs[i] = found[i];
  UNLOCK();
  return true;
}

static bool sameState(const Bulb &a, const Bulb &b) {
  return a.online == b.online && a.on == b.on && a.bright == b.bright && a.mode == b.mode &&
         a.hue == b.hue && a.sat == b.sat && a.temp == b.temp && a.scene == b.scene &&
         a.hasBright == b.hasBright && a.hasColor == b.hasColor && a.hasTemp == b.hasTemp &&
         a.sceneMask == b.sceneMask && !strcmp(a.id, b.id);
}

static bool refreshBulb(int i) {
  Bulb tmp;
  LOCK(); tmp = bulbs[i]; UNLOCK();
  // Missing slots stay offline. Check their exact ID so they can rejoin.
  const char *id = sockets[i].id;
  String payload;
  int code = apiCall(false, String("devices/") + id, "", payload);
  if (code != 200) Serial.printf("Bulb %c: status request code %d\n", 'A' + i, code);
  if (code == 404) {
    LOCK();
    bulbs[i].id[0] = 0;
    bulbs[i].online = false;
    bulbs[i].on = false;
    stateChanged = true;
    UNLOCK();
    return true;
  }
  if (code != 200) return false;
  JsonDocument filter, doc;
  buildDeviceFilter(filter, false);
  auto err = deserializeJson(doc, payload, DeserializationOption::Filter(filter),
                             DeserializationOption::NestingLimit(30));
  const char *state = doc["state"] | "";
  if (err || strcmp(doc["id"] | "", id) ||
      (strcmp(state, "online") && strcmp(state, "offline"))) {
    Serial.printf("Bulb %c: invalid status reply (%s)\n", 'A' + i,
                  err ? err.c_str() : "check id/state");
    return false;
  }
  strlcpy(tmp.id, id, sizeof tmp.id);
  const char *power = parseDevice(doc.as<JsonObjectConst>(), tmp);
  Serial.printf("Bulb %c: %s, power %s\n", 'A' + i, state, power);
  LOCK();
  Bulb &b = bulbs[i];
  // A zero timestamp means no local edits. Accept the first live result even
  // during the first six seconds, but never overwrite an edit made mid-request.
  if (b.lastLocal == tmp.lastLocal && (!b.lastLocal || millis() - b.lastLocal > 6000)) {
    if (!sameState(b, tmp)) stateChanged = true;
    b = tmp;
  }
  UNLOCK();
  return true;
}

static bool refreshAll() {
  bool ok = true;
  for (int i = 0; i < bulbCount; i++) {
    if (uxQueueMessagesWaiting(cmdQueue)) break;     // user commands first
    if (!refreshBulb(i)) ok = false;
  }
  return ok;
}

static JsonObject addAction(JsonArray acts, const char *type, const char *instance) {
  JsonObject a = acts.add<JsonObject>();
  a["type"] = type;
  JsonObject s = a["state"].to<JsonObject>();
  s["instance"] = instance;
  return s;
}

static void addColor(JsonArray acts, const Bulb &b, int h, int s, int v) {
  if (b.rgbModel) {
    addAction(acts, "devices.capabilities.color_setting", "rgb")["value"] = hsvToRgb24(h, s, v);
  } else {
    JsonObject st = addAction(acts, "devices.capabilities.color_setting", "hsv");
    JsonObject val = st["value"].to<JsonObject>();
    val["h"] = h; val["s"] = s; val["v"] = v;
  }
}

static bool executeCmd(const Cmd &c) {
  Bulb snap[MAX_BULBS];
  int n = snapshot(snap);
  JsonDocument doc;
  JsonArray devs = doc["devices"].to<JsonArray>();
  int count = 0;
  for (int i = 0; i < n; i++) {
    if (c.target >= 0 && c.target != i) continue;
    const Bulb &b = snap[i];
    if (!b.online || !b.id[0]) continue;
    bool ok = true;
    switch (c.type) {
      case CMD_BRIGHT: ok = b.hasBright; break;
      case CMD_HUE:    ok = b.hasColor; break;
      case CMD_TEMP:   ok = b.hasTemp || b.hasColor; break;
      case CMD_SCENE:  ok = sceneOk(b, c.a); break;
      default: break;
    }
    if (!ok) continue;
    JsonObject d = devs.add<JsonObject>();
    d["id"] = b.id;
    JsonArray acts = d["actions"].to<JsonArray>();
    if (c.type == CMD_POWER) {
      addAction(acts, "devices.capabilities.on_off", "on")["value"] = (bool)c.a;
    } else {
      addAction(acts, "devices.capabilities.on_off", "on")["value"] = true;   // changing light turns it on
      if (c.type == CMD_BRIGHT) {
        addAction(acts, "devices.capabilities.range", "brightness")["value"] = constrain((int)c.a, b.bMin, b.bMax);
      } else if (c.type == CMD_HUE) {
        addColor(acts, b, c.a, 100, constrain((int)c.b, 1, 100));
      } else if (c.type == CMD_TEMP) {
        if (b.hasTemp)
          addAction(acts, "devices.capabilities.color_setting", "temperature_k")["value"] = constrain((int)c.a, b.tMin, b.tMax);
        else
          addColor(acts, b, 0, 0, b.bright);
      } else if (c.type == CMD_SCENE) {
        addAction(acts, "devices.capabilities.color_setting", "scene")["value"] = SCENES[c.a].id;
      }
    }
    count++;
  }
  if (count == 0) { showToast("No available bulbs"); return false; }

  String body, resp;
  serializeJson(doc, body);
  int code = apiCall(true, "devices/actions", body, resp);
  if (code != 200) {
    char m[64];
    if (code == -100) snprintf(m, sizeof m, "No Wi-Fi connection");
    else snprintf(m, sizeof m, "Command failed (HTTP %d)", code);
    showToast(m);
    return false;
  }
  int errs = 0;
  for (int p = resp.indexOf("\"ERROR\""); p >= 0; p = resp.indexOf("\"ERROR\"", p + 1)) errs++;
  if (errs) {
    showToast(c.target < 0 ? "Some bulbs did not respond" : "Bulb did not respond");
    return false;
  }
  return true;
}

// Radio off until the UI wakes us up (the radio is the biggest power user)
static void sleepUntilWoken() {
  Serial.println("Network: Wi-Fi off (standby)");
  http.end();
  tls.stop();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  wifiAsleep = true;
  while (standbyRequested) vTaskDelay(pdMS_TO_TICKS(50));
  wifiAsleep = false;
  netStatus = NET_CONNECTING;
  Serial.println("Network: Wi-Fi on, reconnecting");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
}

static void netTask(void *) {
  authHeader = String("Bearer ") + YANDEX_TOKEN;
  tls.setInsecure();               // see note at the end of this file
  http.setReuse(true);
  http.setTimeout(10000);
  http.setConnectTimeout(10000);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  setBoot(BOOT_WIFI, "Connecting to Wi-Fi...", WIFI_SSID);
  uint32_t t = millis();
  // The climate screen can enter standby before initial discovery finishes.
  for (;;) {
    if (standbyRequested) {
      sleepUntilWoken();
      setBoot(BOOT_WIFI, "Connecting to Wi-Fi...", WIFI_SSID);
      t = millis();
    }
    if (WiFi.status() == WL_CONNECTED) {
      Serial.printf("Wi-Fi connected, IP %s\n", WiFi.localIP().toString().c_str());
      if (discoverBulbs()) break;
      uint32_t retry = millis();
      while (!standbyRequested && millis() - retry < 10000)
        vTaskDelay(pdMS_TO_TICKS(100));
      t = millis();
      continue;
    }
    vTaskDelay(pdMS_TO_TICKS(250));
    if (millis() - t > 20000) {
      setBoot(BOOT_WIFI, "Wi-Fi is not connecting", "Check name/password (2.4 GHz only)");
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASS);
      t = millis();
    }
  }
  netStatus = NET_OK;
  setBoot(BOOT_READY, "");

  // The home listing lacks live availability. Don't wait a full refresh
  // interval, which can be longer than the hub's awake time.
  uint32_t lastRefresh = millis() - REFRESH_MS;
  uint32_t offlineSince = 0;
  for (;;) {
    // Standby: finish queued commands first, then switch the radio off
    if (standbyRequested && uxQueueMessagesWaiting(cmdQueue) == 0) {
      sleepUntilWoken();
      lastRefresh = millis() - REFRESH_MS;        // re-read the bulbs once back online
      offlineSince = millis();
      continue;
    }
    if (WiFi.status() != WL_CONNECTED) {
      if (!offlineSince) offlineSince = millis();
      // grey dot while (re)connecting, red if it takes longer than 15 s
      netStatus = (millis() - offlineSince < 15000) ? NET_CONNECTING : NET_OFFLINE;
      vTaskDelay(pdMS_TO_TICKS(200));
      continue;
    }
    if (offlineSince) { offlineSince = 0; netStatus = NET_OK; }

    if (!uxQueueMessagesWaiting(cmdQueue) && timerClaim()) {
      netStatus = NET_BUSY;
      bool ok = executeCmd({CMD_POWER, -1, 0, 0});
      if (ok) {
        LOCK();
        if (!uxQueueMessagesWaiting(cmdQueue)) {
          for (int i = 0; i < bulbCount; ++i) bulbs[i].on = false;
          stateChanged = true;
        }
        UNLOCK();
      }
      netStatus = ok ? NET_OK : NET_ERROR;
      lastRefresh = millis() - REFRESH_MS + 7000;
      timerComplete(ok);
      continue;
    }
    Cmd c;
    if (xQueueReceive(cmdQueue, &c, pdMS_TO_TICKS(100)) == pdTRUE) {
      netStatus = NET_BUSY;
      bool ok = (c.type == CMD_REFRESH) ? refreshAll() : executeCmd(c);
      if (c.type == CMD_REFRESH && !ok) showToast("Status check failed");
      netStatus = ok ? NET_OK : NET_ERROR;
      // read the real state back a few seconds after a command
      lastRefresh = (c.type == CMD_REFRESH) ? millis() : millis() - REFRESH_MS + 7000;
      continue;
    }
    if (millis() - lastRefresh > REFRESH_MS) {
      bool ok = refreshAll();
      if (netStatus != NET_BUSY) netStatus = ok ? NET_OK : NET_ERROR;
      lastRefresh = millis();
    }
  }
}

// ----------------------------- public ---------------------------------
void netStart() {
  xTaskCreatePinnedToCore(netTask, "net", 16384, nullptr, 1, nullptr, 0);
}

void netSetStandby(bool standby) { standbyRequested = standby; }
bool netIsAsleep() { return wifiAsleep; }

/*
  Security note: tls.setInsecure() skips checking Yandex's HTTPS certificate.
  Traffic is still encrypted, but someone controlling your network could
  pretend to be Yandex and capture the token. For a home hub this is a common
  shortcut; to harden it, use tls.setCACert(<Yandex root certificate>) instead.
*/
