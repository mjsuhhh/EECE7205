#!/usr/bin/env bash
# Build and run the three practice-set programs. A non-zero status means a
# computed answer disagreed with the expected value or with an independent check.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p output bin
CXX="${CXX:-g++}"
FLAGS=(-std=c++17 -Wall -Wextra -pedantic -O2)

"$CXX" "${FLAGS[@]}" -o bin/gold_mine cpp/gold_mine.cpp
"$CXX" "${FLAGS[@]}" -o bin/lps cpp/lps.cpp
"$CXX" "${FLAGS[@]}" -o bin/max_rectangle cpp/max_rectangle.cpp

./bin/gold_mine | tee output/gold_mine.txt
echo
./bin/lps | tee output/lps.txt
echo
./bin/max_rectangle | tee output/max_rectangle.txt
