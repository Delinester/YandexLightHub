"""Exercise listing and live status requests without connecting to Yandex."""
import io
import json
import sys
import unittest
from pathlib import Path
from unittest.mock import patch
from urllib.error import HTTPError

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import list_bulbs


def response(**fields):
    return io.BytesIO(json.dumps(fields).encode())


def listing(*ids):
    return response(rooms=[dict(id="r", name="Гостиная")], devices=[
        dict(id=i, name="Лампочка", type="devices.types.light", room="r") for i in ids
    ] + [dict(id="other", type="devices.types.sensor")])


def power(value):
    return dict(type="devices.capabilities.on_off", state=dict(value=value))


class BulbStatusTest(unittest.TestCase):
    @patch("list_bulbs.urlopen")
    def test_separates_availability_and_power(self, http):
        http.side_effect = [
            listing("a", "b", "c", "d"),
            response(id="a", state="online", capabilities=[power(True)]),
            response(id="b", state="online", capabilities=[power(False)]),
            response(id="c", state="offline", capabilities=[power(True)]),
            response(id="d", state="online", capabilities=[
                dict(type="devices.capabilities.on_off", state=None)]),
        ]
        lights = list_bulbs.fetch_lights("test-token")
        self.assertEqual(lights[0], ("a", "Лампочка", "Гостиная", "online", "on"))
        self.assertEqual([row[3:] for row in lights[1:]],
                         [("online", "off"), ("offline", "-"), ("online", "unknown")])
        paths = ["user/info", "devices/a", "devices/b", "devices/c", "devices/d"]
        self.assertEqual(http.call_count, len(paths))
        for call, path in zip(http.call_args_list, paths):
            request = call.args[0]
            self.assertEqual(request.get_method(), "GET")
            self.assertEqual(request.full_url, "https://api.iot.yandex.net/v1.0/" + path)
            self.assertEqual(request.get_header("Authorization"), "Bearer test-token")

    @patch("list_bulbs.urlopen")
    def test_one_failure_does_not_hide_the_other_lights(self, http):
        http.side_effect = [
            listing("a", "b", "c", "d", "e", "f"),
            HTTPError("", 404, "", {}, None), TimeoutError(),
            response(id="wrong", state="online"), response(id="d"),
            HTTPError("", 403, "", {}, None),
            response(id="f", state="online", capabilities=[power(True)]),
        ]
        lights = list_bulbs.fetch_lights("test-token")
        self.assertEqual([row[3] for row in lights], [
            "HTTP 404", "network error", "invalid reply", "invalid reply", "HTTP 403", "online"
        ])


if __name__ == "__main__":
    unittest.main()
