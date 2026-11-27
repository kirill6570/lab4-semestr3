#!/usr/bin/env bash
set -eu
cd -- "$(dirname -- "$0")"
case "${1:-}" in cpp|go) ;; *) echo "Язык: cpp или go"; exit 1;; esac
case "${2:-}" in race) task=1;; bank) task=2;; banker) task=3;; *) echo "Пример: race, bank, banker"; exit 1;; esac
"./bin/lab4_$1" "$task" < "examples/$2.in"
