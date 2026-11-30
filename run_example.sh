#!/usr/bin/env bash
set -eu
cd -- "$(dirname -- "$0")"
if [ "${1:-}" = cpp ]; then shift; fi
case "${1:-}" in
  race) task=1;;
  bank) task=2;;
  banker) task=3;;
  *) echo "Пример: race, bank, banker" >&2; exit 1;;
esac
./bin/lab4_cpp "$task" < "examples/$1.in"
