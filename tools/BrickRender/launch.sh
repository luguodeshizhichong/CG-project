#!/bin/sh
set -eu
cd "$(dirname "$0")"
exec >render.log 2>&1
date
if pidof MainUI >/dev/null 2>&1; then
    echo "MainUI is still active. Launch Brick Render from Apps."
    exit 1
fi
export LD_LIBRARY_PATH="/usr/trimui/lib:${LD_LIBRARY_PATH:-/usr/lib}"
./render_check --fullscreen
./render_demo --fullscreen --benchmark
echo "PASS benchmark"
