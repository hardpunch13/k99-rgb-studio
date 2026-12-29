#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
for test in studio-release/tests/*.cpp; do
    name="$(basename "$test" .cpp)"
    "${CXX:-c++}" -std=c++17 -O2 -Wall -Wextra -Werror -IControllers/MCHOSEK99V3Controller -Idependencies/json "$test" -o "$tmp/$name"
    "$tmp/$name"
done
python3 studio-release/tests/test_edit_entry.py qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp
python3 studio-release/tests/test_menu_blackout.py .
