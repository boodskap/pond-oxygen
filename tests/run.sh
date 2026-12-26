#!/bin/sh
# Checks that need no hardware. Needs g++.
# The radio messages and the payload formatter are tested in the receiver's repository.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
g++ -std=c++11 -Wall -Wextra tests/test_logic.cpp -o "$out/logic"
"$out/logic"
# The sketch itself, with a pretend probe and stand-ins for the board and for sensor_node.h
cp firmware/pond_oxygen/pond_oxygen.ino firmware/pond_oxygen/oxygen_probe.h firmware/pond_oxygen/pond_math.h \
  firmware/pond_oxygen/config.h firmware/pond_oxygen/sensor_link.h tests/fake_node/*.h tests/test_sketch.cpp "$out"
g++ -std=c++11 -Wall -Wextra -I"$out" "$out/test_sketch.cpp" -o "$out/sketch"
"$out/sketch"
