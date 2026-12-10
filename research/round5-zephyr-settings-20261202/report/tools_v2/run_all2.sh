#!/bin/sh
# Round 2 rebuild, inside the sandbox. Needs report/work (round 1 caches; produced by tools_v1/run_all.sh).
set -e
here="$(cd "$(dirname "$0")" && pwd)"
sh "$here/genoffsets.sh"                     # zgen/zephyr/offsets.h from Zephyr's own offsets.c
python3 -I "$here/run2.py" --rebuild         # compile new refs, score, evaluate v1 and v1+v2
python3 -I "$here/report2.py"                # tables -> report/work2/*.md
