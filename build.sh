#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
bash test.sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo "$@"
cmake --build build --parallel --target unsnapped_camera_package
printf '\nBuilt %s\n' "$PWD/build/mods/unsnapped_camera.dusk"
