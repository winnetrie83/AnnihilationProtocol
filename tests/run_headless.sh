#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
build="$(mktemp -d)"
trap 'rm -rf "$build"' EXIT
mapfile -t dirs < <(find src -type d)
includes=()
for d in "${dirs[@]}"; do includes+=("-I$d"); done
g++ -std=c++17 -O1 -Wall -Wextra -pthread "${includes[@]}" tests/headless_regression.cpp src/map/{map_data,prefab,map_file}.cpp src/world/*.cpp src/tanks/*.cpp src/network/{tcp,lan}.cpp -o "$build/headless_regression"
"$build/headless_regression"
