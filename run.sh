#!/usr/bin/env bash
set -eu
cd -- "$(dirname -- "$0")"
mkdir -p bin
language="${1:-cpp}"
if [ "$#" -gt 0 ]; then shift; fi
case "$language" in
  cpp)
    g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -pthread \
      main.cpp RaceCondition.cpp BankVariant10.cpp BankersAlgorithm.cpp \
      -o bin/lab4_cpp
    exec ./bin/lab4_cpp "$@"
    ;;
  go)
    (cd go && go build -o ../bin/lab4_go .)
    exec ./bin/lab4_go "$@"
    ;;
  *) echo "Использование: bash run.sh cpp|go [номер задания]" >&2; exit 1 ;;
esac
