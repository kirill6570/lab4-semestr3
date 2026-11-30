#!/usr/bin/env bash
set -eu
cd -- "$(dirname -- "$0")"
mkdir -p bin
# Сохраняется совместимость с прежним вызовом: bash run.sh cpp.
if [ "${1:-}" = cpp ]; then shift; fi
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -pthread \
  main.cpp RaceCondition.cpp BankVariant10.cpp BankersAlgorithm.cpp \
  -o bin/lab4_cpp
if [ "${1:-}" = --build-only ]; then exit 0; fi
exec ./bin/lab4_cpp "$@"
