#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GECKO_DIR="${1:-${REPO_ROOT}/gecko-src}"

cd "${GECKO_DIR}"
./mach package
echo "[Oxygen] Package artifacts written to ${GECKO_DIR}/obj-oxygen-release/dist/"
