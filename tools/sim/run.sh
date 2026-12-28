#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The FM-1 in the browser: builds the simulator if something changed, then runs it on http://127.0.0.1:PORT
#   sh tools/sim/run.sh [PORT]        (needs a C compiler, and python3 for the tables the first time)
# What the simulated FM-1 saves is kept in build/sim/flash.bin.
set -e
cd "$(dirname "$0")/../.."
PORT="${1:-8792}"
OUT=build/sim
PY=python3; [ -x build/venv/bin/python ] && PY=build/venv/bin/python
mkdir -p "$OUT" build/gen
for t in tables samples drumkits fm6_patches font icons; do
    h=build/gen/felucca_$t.h
    [ "$t" = fm6_patches ] && h=build/gen/felucca_fm6.h
    [ -f "$h" ] || "$PY" "tools/gen_$t.py" "$h"
done
if [ ! -x "$OUT/sim" ] || [ -n "$(find firmware/src firmware/hal build/gen tools/sim tests/editor_host.c tests/hostsim.c -type f -newer "$OUT/sim" | head -1)" ]; then
    sed -n '/^UI_SMALL static void felucca_init(void)/,/^}/p' firmware/src/main.c > "$OUT/boot.h"
    ${CC:-cc} -std=gnu11 -O2 -w -I"$OUT" -Ibuild/gen -Ifirmware/src -Ifirmware/hal -o "$OUT/sim" tools/sim/sim.c -lm
fi
exec "$OUT/sim" "$PORT" "$OUT/flash.bin" tools/sim/index.html
