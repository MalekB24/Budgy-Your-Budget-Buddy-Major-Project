#!/usr/bin/env bash
# Compiles the Budgy C++ core (src/core) and the web bridge (src/web) into
# WebAssembly with Emscripten. Output goes to web/src/wasm/.
#
# Requires Emscripten (emcc). Install it once with:
#   git clone https://github.com/emscripten-core/emsdk.git
#   cd emsdk && ./emsdk install 4.0.10 && ./emsdk activate 4.0.10
#   source ./emsdk_env.sh
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$ROOT/web/src/wasm"
mkdir -p "$OUT"

emcc -std=c++17 -O2 \
  -I"$ROOT/src/core" \
  "$ROOT"/src/core/*.cpp \
  "$ROOT/src/web/BudgyWeb.cpp" \
  -lembind \
  -sMODULARIZE=1 \
  -sEXPORT_ES6=1 \
  -sEXPORT_NAME=createBudgyModule \
  -sENVIRONMENT=web,worker,node \
  -sALLOW_MEMORY_GROWTH=1 \
  -sFILESYSTEM=1 \
  -o "$OUT/budgy_core.js"

echo "Built $OUT/budgy_core.js and budgy_core.wasm"
