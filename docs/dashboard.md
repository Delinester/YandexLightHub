# Light Hub dashboard

![Dashboard, graphs, timers, diagnostics and OTA rendered with sample data](hub-screens.png)

These are simulations of the 320 × 240 display. The Diagnostics preview predates removal of the LED test. The example IP, measurements and update password are fictional.

## Using the screen

| Gesture | Result |
| --- | --- |
| Tap the clock or timer | Start or replace a countdown to switch **all** lights off in 15, 30, 45 or 60 minutes. Tap **Cancel timer** to clear it before sending. |
| Tap a sensor card | Open the last 24 hours. Tap the graph to inspect a five-minute interval. Tap **7 days** for the seven previous local calendar days. |
| Tap the gold bottom bar | Open the light controls. Use the top-left arrow to return. Tap the count at the top of the room to refresh bulb states. |
| Hold the top-right Wi-Fi indicator for five seconds | Open Diagnostics. A short progress line appears as you hold. |
| Hold the LCD during startup | Release when prompted to recalibrate the touchscreen. |

The small arrows compare the live reading with the sample an hour ago. A dash indicates no change. The lights count reflects the last known state while Wi-Fi reconnects.

The locator LED stays off at startup and while the screen is awake. The default standby pulse lasts 200 ms and repeats every 2.2 seconds. Adjust `STANDBY_LED_INTERVAL_MS` and `STANDBY_LED_PULSE_MS` in `config.h` to change the timing.

A timer runs through standby and uses elapsed time so clock corrections cannot change its duration. At expiry, the hub requests Wi-Fi without lighting up the display. If the request cannot start within two minutes, it expires. Once sending starts it cannot be cancelled. A reboot clears timers.

## Living room

![Simulated firmware screen with the chandelier and corner desk](chandelier/room.png)

The five sockets use the IDs in `config.h` and the coordinates in [fixture.h](../fixture.h). B faces the TV, C and A are on the left and right, and D and E face the couch. The desk fills the bottom-right corner. Furniture is decorative.

To check the IDs, run `python3 list_bulbs.py` from the project directory. Paste your Yandex OAuth token at the hidden prompt or set `YANDEX_TOKEN` in the environment. The script needs only Python 3 and [read access to the Yandex Smart Home API](https://yandex.ru/dev/dialogs/smart-home/doc/en/concepts/platform-protocol) (`iot:view`). It lists all lights, including offline ones. Match IDs to the physical bulbs before editing `BULB_ID_A` through `BULB_ID_E` in `config.h`. The order of the results does not determine the socket letters.

- Tap a bulb to toggle it on release. Slide away before releasing to cancel.
- Hold a bulb for 550 ms to edit its brightness, color, white temperature or mode. Opening the editor leaves power unchanged. Applying a setting turns the bulb on.
- Tap **ALL** in the center to edit the connected bulbs together. Tap **All off** at the top right to switch them off. When all are off, the same button switches them on.
- A red exclamation mark means the bulb is offline or missing. Tap it to see which. A dark bulb without the mark is switched off. Group commands and the sleep timer use the mapped online lights only.
- From **Color** or **Modes**, tap **< Room** to return. The arrow in the room opens the climate dashboard.

The room background is built into the firmware. To regenerate it after changing the artwork, run `python3 docs/chandelier/export_room.py` with Playwright and Chromium installed. No extra tools are needed to compile the checked-in artwork.

### Troubleshooting bulb status

The hub checks each socket at startup and after wake. Tap the room's light count to check again. Serial Monitor at 115200 baud shows which sockets matched the home listing and the result of each status request. HTTP 404 means the device ID could not be found. A temporary request error leaves the previous reading in place.

The Python script queries [each device's current status](https://yandex.ru/dev/dialogs/smart-home/doc/en/concepts/platform-device-info) separately. Compare **Connection** (online or offline) with **Power** (on or off). An online light with unknown power has no usable on/off reading. Keep your token private.

## Time and measurements

The default time zone is Tashkent (UTC+5). Change the POSIX `HUB_TIMEZONE` value or the two NTP hosts in `config.h` if needed. The hub tries to synchronize over Wi-Fi. In extended standby it requests a refresh after six hours, with 30-second connection windows every 15 minutes while overdue.

The DHT11 updates about every 2.5 seconds on the dashboard and diagnostics pages. The hub logs one valid temperature and humidity pair per five-minute interval, including in standby. The rolling chart has 288 positions. Gaps mean missing readings. Tap a gap to see its time. The graph displays the start of each interval.

At local midnight the hub saves the previous day's minimum, arithmetic mean, maximum and valid sample count for both measurements. The seven-day view excludes today. A restart recovers the journal from ESP32 Preferences and completes any interrupted day on the next valid clock. Keep flash erase disabled to preserve readings and touch calibration. An error in the Storage row means some readings may only be in RAM.

Before the first valid clock, up to 288 samples are buffered in RAM. They are dated from elapsed time after sync. A power loss before sync discards that buffer. Once synchronized, the clock and logging continue during Wi-Fi outages as long as the hub stays powered.

## Diagnostics and updates

Diagnostics includes Wi-Fi IP and signal strength, uptime, free heap, reset reason, time sync, distance, touch coordinates, DHT status, flash storage, online bulb count and the most recent HTTP response time. **Calibrate** starts three-point calibration. **Restart** asks for confirmation.

1. For the first installation, connect by **USB**. Use the ESP32 Arduino core and the uPesy ESP32 WROOM or ESP32 Dev Module profile. Select 4 MB flash and **Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS)**. The sketch includes a matching `partitions.csv`. The old Huge APP layout needs this one-time USB migration. Back up any separate SPIFFS data before switching layouts.
2. For later updates, connect the computer and hub to the same trusted LAN. Finish or cancel any timer. Hold the dashboard Wi-Fi indicator for five seconds, then tap **OTA**.
3. Select the **light-hub** network port in Arduino IDE, keep the same board and partition settings, upload the sketch and enter the session password displayed on the LCD. The hub stays awake. Keep power connected until the update finishes and the hub restarts.
4. **Back** closes the listener. It also closes after five minutes of waiting, loss of Wi-Fi or an upload error. Reopening generates a fresh password. If discovery fails, check local mDNS and firewall settings. USB remains available.

Use a trusted network. Keep the update port private and treat compiled firmware as confidential because the sketch embeds credentials. Use USB for future partition layout changes.

## Verification

Run `bash tests/run.sh` from the project root on Linux with Python 3 and a C++17 version of g++. The tests use simulated Yandex responses and require no token. They also simulate flash, time, Wi-Fi and DHT samples and cover daily rollover, weekly retention, power-cycle recovery, sensor errors, offline buffering, timer expiry and cancellation, clock changes and millis rollover.

For a hardware check after the first USB flash, verify the clock, sensor readings and touch alignment. Check that the locator flashes in standby and the chart gains a point in the next five-minute interval. With a test bulb, let a 15-minute timer run in standby. Check that the display stays off and the bulb switches off. Finally upload the same sketch over the network and confirm the chart survives reboot.
