#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
mkdir -p build/tests
for test in stick orbit camera_effects area_transition; do
  "${CXX:-g++}" -std=c++20 -O2 "tests/${test}_test.cpp" -o "build/tests/${test}_test"
  "build/tests/${test}_test"
done
