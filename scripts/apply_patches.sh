#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GECKO_DIR="${1:-${REPO_ROOT}/gecko-src}"

if [ ! -d "${GECKO_DIR}" ]; then
  echo "ERROR: Gecko source directory '${GECKO_DIR}' not found. Run scripts/fetch_gecko.sh first."
  exit 1
fi

echo "[Oxygen] Syncing Oxygen C++20 modules, branding, and assets into ${GECKO_DIR}..."
rsync -a "${REPO_ROOT}/oxygen/" "${GECKO_DIR}/oxygen/"
rsync -a "${REPO_ROOT}/browser/branding/oxygen/" "${GECKO_DIR}/browser/branding/oxygen/"
rsync -a "${REPO_ROOT}/assets/" "${GECKO_DIR}/oxygen/assets/"
mkdir -p "${GECKO_DIR}/build/mozconfig"
rsync -a "${REPO_ROOT}/build/mozconfig/" "${GECKO_DIR}/build/mozconfig/"

echo "[Oxygen] Applying Gecko patch series..."
while IFS= read -r patch; do
  [[ -z "${patch}" || "${patch}" == \#* ]] && continue
  echo "  -> Applying ${patch}"
  git -C "${GECKO_DIR}" apply --check "${REPO_ROOT}/patches/gecko/${patch}"
  git -C "${GECKO_DIR}" apply "${REPO_ROOT}/patches/gecko/${patch}"
done < "${REPO_ROOT}/patches/gecko/series"

echo "[Oxygen] All patches and Oxygen source modules applied cleanly."
