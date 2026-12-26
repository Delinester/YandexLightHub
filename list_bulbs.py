#!/usr/bin/env python3
"""List Yandex Smart Home lights. Set YANDEX_TOKEN or paste it at the prompt."""

import json
import os
from getpass import getpass
from http.client import HTTPException
from urllib.error import HTTPError
from urllib.parse import quote
from urllib.request import Request, urlopen


def get_json(token, path):
    request = Request("https://api.iot.yandex.net/v1.0/" + path)
    request.add_unredirected_header("Authorization", f"Bearer {token}")
    with urlopen(request, timeout=15) as response:
        return json.load(response)


def light_status(token, device_id):
    # /user/info lists devices, but only /devices/{id} reports availability.
    try:
        device = get_json(token, "devices/" + quote(device_id, safe=""))
        if device.get("id") != device_id or device.get("state") not in ("online", "offline"):
            return "invalid reply", "-"
        if device["state"] == "offline":
            return "offline", "-"
        for cap in device.get("capabilities", []):
            if cap.get("type") == "devices.capabilities.on_off":
                power = (cap.get("state") or {}).get("value")
                if isinstance(power, bool):
                    return "online", "on" if power else "off"
        return "online", "unknown"
    except HTTPError as exc:
        return f"HTTP {exc.code}", "-"
    except (OSError, HTTPException):
        return "network error", "-"
    except (ValueError, TypeError, AttributeError):
        return "invalid reply", "-"


def fetch_lights(token):
    home = get_json(token, "user/info")
    if not isinstance(home, dict) or not isinstance(home.get("devices"), list):
        raise ValueError("Missing device list")
    rooms = {r["id"]: r["name"] for r in home.get("rooms", [])}
    lights = []
    for device in home["devices"]:
        kind = device.get("type", "")
        if kind == "devices.types.light" or kind.startswith("devices.types.light."):
            lights.append((device["id"], device["name"], rooms.get(device.get("room"), "-"),
                           *light_status(token, device["id"])))
    return lights


def main():
    token = (os.getenv("YANDEX_TOKEN") or getpass("Yandex OAuth token: ")).strip()
    if not token or not token.isascii() or not token.isprintable() or " " in token:
        raise SystemExit("Enter just the token, without the Bearer prefix.")
    try:
        lights = fetch_lights(token)
    except HTTPError as exc:
        if exc.code in (401, 403):
            raise SystemExit(f"HTTP {exc.code}. Check the token and its iot:view permission.")
        raise SystemExit(f"Yandex API returned HTTP {exc.code}.")
    except (OSError, HTTPException):
        raise SystemExit("Could not reach Yandex. Check the network and try again.")
    except (ValueError, KeyError, TypeError, AttributeError):
        raise SystemExit("Unexpected device data from Yandex.")

    if not lights:
        print("No lights found for this account.")
        return
    print("ID\tName\tRoom\tConnection\tPower")
    for light in lights:
        print(*light, sep="\t")


if __name__ == "__main__":
    main()
