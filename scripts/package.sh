#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GECKO_DIR="${1:-gecko-src}"
TARGET="${2:-linux-x64}"
export MOZCONFIG="$(cd "$GECKO_DIR" && pwd)/build/mozconfig/${TARGET}.mozconfig"
export MACH_NO_TELEMETRY=1
export MOZ_NOSPAM=1
export PYTHONUNBUFFERED=1

cd "${GECKO_DIR}"
./mach --no-interactive package < /dev/null
echo "[Oxygen] Package artifacts written to ${GECKO_DIR}/obj-oxygen-release/dist/"
