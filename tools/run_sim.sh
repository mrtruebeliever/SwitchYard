#!/bin/bash
# Compiles and runs the simulation for both watches: tools/run_sim.sh [level]
cd "$(dirname "$0")/.." && O=${OUT:-${TMPDIR:-/tmp}} && for r in "" -DPBL_ROUND; do gcc -g -O2 -Wall -fsanitize=address,undefined $r -Isrc/c tools/sim.c src/c/rail.c -o "$O/sim$r" && "$O/sim$r" "$@" || exit 1; done
