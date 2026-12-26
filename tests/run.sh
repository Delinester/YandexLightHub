#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
python3 -B tests/list_bulbs_test.py
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
out="$tmp/test"
# A clean checkout has no private configuration. Use the template for host tests.
cp config.example.h "$tmp/config.h"
g++ -std=c++17 -Wall -Wextra -Werror -Itests/fakes -I. -I"$tmp" tests/history_test.cpp history.cpp -o "$out"
"$out"
g++ -std=c++17 -Wall -Wextra -Werror -Itests/fakes -I. -I"$tmp" tests/services_test.cpp services.cpp history.cpp -Wl,--wrap=time -o "$out"
"$out"
g++ -std=c++17 -Wall -Wextra -Werror -I. -I"$tmp" tests/fixture_test.cpp -o "$out"
"$out"
