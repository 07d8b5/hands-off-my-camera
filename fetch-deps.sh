#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
mkdir -p deps
if [[ ! -d deps/dusklight/.git ]]; then
  git clone --depth 1 --branch v2.0.3 https://github.com/TwilitRealm/dusklight.git deps/dusklight
fi
git -C deps/dusklight submodule update --init --depth 1 extern/aurora
if [[ ! -d deps/SDL/.git ]]; then
  git clone --depth 1 --branch release-3.2.10 https://github.com/libsdl-org/SDL.git deps/SDL
fi
