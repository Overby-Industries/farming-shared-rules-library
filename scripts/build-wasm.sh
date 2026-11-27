#!/bin/bash
# Compile the farm rules for the browser: dist/farm-rules.mjs (the loader, an ES module) and dist/farm-rules.wasm, plus
# dist/build-info.json (which source and which Emscripten made them). Needs Emscripten (em++ on the PATH): in Debian or WSL
# "sudo apt install emscripten", or any emsdk.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p dist
em++ -std=c++17 -O3 -Wall -Wextra -Werror -I core \
  -lembind \
  -sMODULARIZE=1 -sEXPORT_ES6=1 -sEXPORT_NAME=createFarmRules \
  -sENVIRONMENT=web,worker,node \
  -sALLOW_MEMORY_GROWTH=1 \
  -sDYNAMIC_EXECUTION=0 \
  bindings/web/farm_bindings.cpp -o dist/farm-rules.mjs
safe=(-c "safe.directory=$(pwd)")
commit=$(git "${safe[@]}" rev-parse --short HEAD 2>/dev/null || echo none)
if [ -n "$(git "${safe[@]}" status --porcelain -- core bindings 2>/dev/null)" ]; then commit="$commit+uncommitted"; fi
emver=$(em++ --version | head -1 | grep -oE '[0-9]+\.[0-9]+\.[0-9]+' | head -1)
printf '{\n  "sourceCommit": "%s",\n  "emscripten": "%s"\n}\n' "$commit" "$emver" > dist/build-info.json
ls -l dist | awk 'NR>1 {printf "   dist/%s  %d KB\n", $9, ($5 + 512) / 1024}'
cat dist/build-info.json
