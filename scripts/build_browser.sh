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
node - <<'JS'
require('./build/town.js')().then(m=>{
  const send = m.cwrap('our_town_board','string',['string']);
  for(const line of ['new A:r,B:b,C:g 111','win A','open A']){
    const result=JSON.parse(send(line));
    if(!result.state)throw Error(result.error);
  }
  if(JSON.parse(send('state')).state.players[0].door!=='open')throw Error('Door did not open');
});
JS
if test -f web/index.html; then python3 scripts/package_browser.py; fi
