#!/bin/sh
# Rebuild everything from scratch inside the sandbox: compile refs, tokenize, score, tune, write reports.
set -e
here="$(cd "$(dirname "$0")" && pwd)"
python3 -I "$here/pipeline.py" --rebuild
python3 -I "$here/analyze.py"
python3 -I "$here/report.py"
