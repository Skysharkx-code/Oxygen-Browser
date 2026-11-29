#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GECKO_DIR="${1:-${REPO_ROOT}/gecko-src}"
PLATFORM="${2:-linux-x64}"

export MOZCONFIG="${GECKO_DIR}/build/mozconfig/${PLATFORM}.mozconfig"
echo "[Oxygen] Building Oxygen Browser v1.0.0 with MOZCONFIG=${MOZCONFIG}"
cd "${GECKO_DIR}"
./mach build
echo "[Oxygen] Build complete."
