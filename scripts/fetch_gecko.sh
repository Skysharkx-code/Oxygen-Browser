#!/usr/bin/env bash
set -euo pipefail

GECKO_TAG="${1:-FIREFOX_153_8_0esr_RELEASE}"
TARGET_DIR="${2:-gecko-src}"

echo "[Oxygen] Fetching Mozilla Gecko baseline (${GECKO_TAG}) into ${TARGET_DIR}..."
if [ -d "${TARGET_DIR}/.git" ]; then
  git -C "${TARGET_DIR}" fetch --depth=1 origin "refs/tags/${GECKO_TAG}:refs/tags/${GECKO_TAG}"
  git -C "${TARGET_DIR}" checkout "${GECKO_TAG}"
else
  git clone --depth=1 --branch "${GECKO_TAG}" https://github.com/mozilla/gecko-dev.git "${TARGET_DIR}"
fi
echo "[Oxygen] Gecko baseline (${GECKO_TAG}) ready."
