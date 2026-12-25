#!/bin/sh
# Bygger og kjører en test på Linux: sh bygg_test.sh <navn> [argumenter]
set -e; cd "$(dirname "$0")"; mkdir -p /tmp/skift; n=$1; shift
for f in Kjerne/*.cpp; do o=/tmp/skift/$(basename $f .cpp).o; if [ ! -f $o ] || [ -n "$(find Kjerne -newer $o -print -quit)" ]; then g++ -std=c++20 -O3 -Wall -Wextra -Wno-misleading-indentation -Wno-missing-field-initializers -Wno-switch -Wno-dangling-reference -c $f -o $o.ny && mv $o.ny $o & fi; done; wait
g++ -std=c++20 -O3 Tester/$n.cpp /tmp/skift/*.o -lz -pthread -o /tmp/skift/t_$n; /tmp/skift/t_$n "$@"
