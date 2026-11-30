#!/usr/bin/env bash
set -euo pipefail

GECKO_DIR="${1:-gecko-src}"
ABS_GECKO="$(cd "$GECKO_DIR" && (pwd -W 2>/dev/null || pwd))"

unset CI
export MOZCONFIG="${ABS_GECKO}/build/mozconfig/windows-x64.mozconfig"
export MACH_NO_TELEMETRY=1
export MOZ_NOSPAM=1
export PYTHONUNBUFFERED=1

cd "$GECKO_DIR"
./mach --no-interactive bootstrap --application-choice=browser < /dev/null
