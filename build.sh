#!/bin/sh
# build.sh - compiles the engine and the test programs (Linux / macOS / Windows Git Bash with MSYS2 g++).
set -e
g++ -std=c++17 -O2 -pthread programs/stackmole.cpp -o stackmole -lz
for test in tests/test_*.cpp; do
    g++ -std=c++17 -O2 -pthread "$test" -o "$(basename "$test" .cpp)" -lz
done
echo "Built ./stackmole and the test programs (./test_parser, ./test_lexicon, ./test_index, ./test_barrels)"
