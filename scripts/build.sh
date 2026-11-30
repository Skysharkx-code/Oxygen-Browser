#!/usr/bin/env bash
set -euo pipefail

GECKO_DIR="${1:-gecko-src}"
TARGET="${2:-linux-x64}"

export MOZCONFIG="$(cd "$GECKO_DIR" && pwd)/build/mozconfig/${TARGET}.mozconfig"
export MACH_NO_TELEMETRY=1
export MOZ_NOSPAM=1
export PYTHONUNBUFFERED=1

echo "[Oxygen] Building Oxygen Browser v1.0.0 with MOZCONFIG=${MOZCONFIG}"
cd "$GECKO_DIR"

./mach --no-interactive configure < /dev/null
./mach --no-interactive build -v < /dev/null
