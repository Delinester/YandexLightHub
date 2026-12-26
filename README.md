# Yandex Light Hub

[Читать по-русски](README.ru.md) · [Wiring](docs/wiring.svg) · [Print files](enclosure/Hub-220.3mf) · [Assembly guide](enclosure/Guide.pdf)

An ESP32 touchscreen for a five-bulb chandelier. Tap a bulb on the room plan to toggle it. Hold to change brightness or colour. Tap **ALL** to adjust all five.

<p align="center">
  <img src="docs/photos/front-retouched.jpg" width="46%" alt="Finished yellow hub with the room controls open, DHT11 on the left and ultrasonic sensor on the right">
  <img src="docs/photos/side-retouched.jpg" width="46%" alt="Side view showing the printed shell, USB cable and pen holder">
  <br><em>Photos of the assembled hub, retouched with AI.</em>
</p>

Walk up to the hub and the screen wakes. Tap **Lights** for the room plan, the clock to set a timer for turning off the lights, or either reading for a 24-hour graph and weekly stats.

<p>
  <img src="docs/climate-preview.png" width="32%" alt="Clock and climate dashboard">
  <img src="docs/chandelier/room.png" width="32%" alt="Room view with five bulbs and an ALL button">
  <img src="docs/chandelier/bulb.png" width="32%" alt="Brightness, colour and white temperature controls">
</p>

Try the [UI demo](docs/chandelier/index.html) locally. The firmware uses the first layout. The previews use sample data.

## Parts

| Part | What to look for |
| --- | --- |
| ESP32 DevKit | ESP32-WROOM-32, 4 MB flash, USB data cable and 5 V USB power |
| 2.4″ ILI9341 TFT | 320 × 240, **8-bit parallel** Uno shield with resistive touch and a 5 V supply input. The SPI version uses a different driver. |
| HC-SR04 | Standard 5 V ultrasonic module. Use 1 kΩ and 2 kΩ for the ECHO divider. |
| DHT11 | Three-pin module rated for 3.3 V, with a data pull-up |
| Locator | 5 mm blue LED and a series resistor, e.g. 330 Ω |
| Display power switch | S9012 PNP, BC547C NPN, three 1 kΩ and two 10 kΩ resistors. You can skip this circuit for a bench test. |
| Assembly | 40 × 60 mm perfboard, short wires, headers and a stylus or pen |

You also need 2.4 GHz Wi-Fi and lights already working in **Дом с Алисой**. Bulb control uses the Yandex cloud. The ESP32 reads the climate sensor locally.

## Wiring

Unplug USB before wiring. Use [GPIO numbers](pins.h) and check the pinout of each transistor. All grounds are common. [Printable diagram](docs/wiring.pdf)

[![Complete wiring diagram for the ESP32, display, sensors and LED](docs/wiring.svg)](docs/wiring.svg)

- **HC-SR04** — [ECHO is a 5 V output](https://learn.adafruit.com/ultrasonic-sonar-distance-sensors/pinouts). Fit the divider shown above before connecting GPIO34.
- **DHT11** — If the module lacks a pull-up, add [10 kΩ between DATA and 3.3 V](https://learn.adafruit.com/dht/connecting-to-a-dhtxx-sensor).
- **TFT** — Touch shares D6, D7, WR and RS. Leave 3V3 open. To skip the switch, power the shield’s 5V input from USB 5 V and set `PIN_DISPLAY_POWER` to `-1` in `pins.h`. The backlight will stay on in standby.

## Set up your lights

1. Copy [config.example.h](config.example.h) to `config.h` beside the sketch. Edit only the copy. Fill in `WIFI_SSID` and `WIFI_PASS`.
2. [Register a Yandex OAuth app](https://oauth.yandex.ru/client/new) with [`iot:view` and `iot:control`](https://yandex.ru/dev/dialogs/smart-home/doc/en/concepts/platform-protocol). For a manual token, set the redirect URI to `https://oauth.yandex.ru/verification_code`. Sign in with the account that owns the lights and [get a token](https://yandex.ru/dev/id/doc/ru/tokens/debug-token). Paste just the token into `YANDEX_TOKEN`.
3. Run `python3 list_bulbs.py` or `py list_bulbs.py` on Windows. Paste the token at the hidden prompt. The script uses only Python's standard library and makes read-only requests.
4. Put the IDs into `BULB_ID_A` through `BULB_ID_E` in `config.h`. If every bulb has the same name, switch on just one in the app and rerun the script. Match the **Power** column to the physical bulb. Keep all five supplied with mains power.

| Screen position | Upper right | Top, by the TV | Upper left | Lower left | Lower right |
| --- | --- | --- | --- | --- | --- |
| Bulb | A | B | C | D | E |

Keep `config.h` and compiled firmware private. Both contain credentials. The current [Yandex client](yandex_api.cpp) skips server certificate verification. Use it only on a trusted network.

## Flash and test

1. Keep the sketch folder named `YandexLightHub`. Open [YandexLightHub.ino](YandexLightHub.ino) in Arduino IDE. Install **esp32 by Espressif Systems** in Boards Manager.
2. In Library Manager install **Adafruit GFX Library**, **ArduinoJson 7** and **DHT sensor library by Adafruit**. Accept their dependencies. The TFT and touch drivers are included.
3. Select **uPesy ESP32 WROOM** or **ESP32 Dev Module**, 4 MB flash and **Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS)**. Choose the USB port and upload.
4. Hold the screen during startup until **Release to calibrate** appears. Let go and tap the three crosses. If the display is upside down, change `SCREEN_ROTATION` from `1` to `3` and upload again.
5. Tap **Lights** and test one bulb. A dark circle means off. A red **!** means offline or missing. Tap the counter to refresh. Serial Monitor at **115200 baud** shows the result for each socket.

Defaults in `config.h` are Tashkent time (`HUB_TIMEZONE`), 50 cm (`WAKE_DISTANCE_CM`) and 10 seconds before standby (`STANDBY_DELAY_S`). The blue LED flashes only in standby. Hold the Wi-Fi icon for five seconds for [diagnostics and OTA updates](docs/dashboard.md#diagnostics-and-updates).

## Print the case

Start with the [LCD test frame](enclosure/checks/LCD-test-R8.3mf) at 100%. This build uses a **70 × 54 mm PCB** with **60 × 44 mm glass**. The wider strip with the display LED goes on the left when viewed from the front. Leave the printable face in its supplied orientation.

- [Full 220 × 220 mm plate](enclosure/Hub-220.3mf) or [individual STLs](enclosure/print/) — one face, one hood, one base, three bridges and four tabs.
- Fasteners — eight 3 × 10 mm and ten 2.5 × 8 mm screws for plastic, plus two M2 × 14 mm screws with nuts and washers.
- [Assembly guide](enclosure/Guide.pdf) — full-scale fit template and cable routing. [Enclosure notes](enclosure/README.md) cover adjustments.
- [LCD diagnostics](diagnostics/) — standalone sketches for a white or intermittent display. Uploading one replaces the hub firmware.

Run `bash tests/run.sh` on Linux with Python 3 and g++ (C++17). Tests run offline.
