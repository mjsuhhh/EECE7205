#!/bin/sh
cd "$(dirname "$0")"
g++ -std=c++17 -Wall -Wextra -Wpedantic -O2 -o planner src/main.cpp || exit 1
./planner --test
