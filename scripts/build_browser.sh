#!/usr/bin/env bash
# Compile exactly the same C++ rules and OTL parser for an offline browser.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
sources=(src/{auth,util,audit,extension,resolver,scenario,setup}.cpp src/game_*.cpp src/terminal_*.cpp web/board.cpp)
em++ -std=c++17 -Iinclude -O2 -fexceptions "${sources[@]}" --no-entry \
  -sSINGLE_FILE=1 -sMODULARIZE=1 -sEXPORT_NAME=createTown -sALLOW_MEMORY_GROWTH=1 \
  -sEXPORTED_FUNCTIONS='["_our_town_board"]' -sEXPORTED_RUNTIME_METHODS='["cwrap"]' \
  -o build/town.js
node tests/board_test.cjs
python3 scripts/package_browser.py
