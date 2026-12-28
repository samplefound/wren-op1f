#!/bin/bash
# Holds Sus, Color and Flip to Found OS's source. Give it the found-os folder:      ./versions.sh WORK/found-os
set -eo pipefail
cd "$(dirname "$0")"; F="$(cd "${1:?give the found-os folder}" && pwd)/src"; W="$(mktemp -d)"
g++ -std=gnu++20 -O2 -Wall -Wextra -Wno-unused -I. -I"$F" test_versions.cpp -o "$W/t"
echo "== against Found OS's versions, in three parts"
pids=(); for i in 0 1 2; do "$W/t" $i > "$W/o$i" & pids+=($!); done
r=0; for p in "${pids[@]}"; do wait "$p" || r=1; done; cat "$W"/o?; [ $r = 0 ] || { echo FAILED; exit 1; }
