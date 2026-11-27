#!/usr/bin/env bash
set -eu
cd -- "$(dirname -- "$0")"
mkdir -p bin
g++ -std=c++17 -O2 -Wall -Wextra -pthread proga27/11.cpp -o bin/lecture_examples
exec ./bin/lecture_examples
