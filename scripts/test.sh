#!/bin/bash
# The rules' tests, natively with g++ and clang++ and as WebAssembly with em++ (run by node). Warnings are errors.
# Needs CMake, g++, clang++, Emscripten and Node.js (on Debian or WSL: apt install cmake g++ clang emscripten).
set -euo pipefail
cd "$(dirname "$0")/.."
for cxx in g++ clang++; do
  cmake -S . -B "build-$cxx" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="$cxx" -DCMAKE_CXX_FLAGS=-Werror > /dev/null
  cmake --build "build-$cxx" -j > /dev/null
  echo "$cxx: $("./build-$cxx/farm_tests" | tail -1)"
done
mkdir -p build-wasm
em++ -std=c++17 -O2 -Wall -Wextra -Werror -I core tests/test_*.cpp -sALLOW_MEMORY_GROWTH=1 -sEXIT_RUNTIME=1 -o build-wasm/farm_tests.js
echo "em++ (WebAssembly, run by node): $(node build-wasm/farm_tests.js | tail -1)"
