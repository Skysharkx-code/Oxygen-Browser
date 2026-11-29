#!/usr/bin/env bash
set -euo pipefail

REQUESTED_TAG="${1:-FIREFOX_153_8_0esr_RELEASE}"
TARGET_DIR="${2:-gecko-src}"

REPOS=(
  "https://github.com/mozilla-firefox/firefox.git"
  "https://github.com/mozilla/gecko-dev.git"
)

REPO_URL=""
RESOLVED_TAG=""

for url in "${REPOS[@]}"; do
  echo "[Oxygen] Checking upstream repository ${url}..."
  if git ls-remote --exit-code --tags "${url}" "refs/tags/${REQUESTED_TAG}" >/dev/null 2>&1; then
    REPO_URL="${url}"
    RESOLVED_TAG="${REQUESTED_TAG}"
    break
  fi
  LATEST_ESR="$(git ls-remote --tags "${url}" 'refs/tags/FIREFOX_*esr_RELEASE' 2>/dev/null \
    | awk -F'refs/tags/' '{print $2}' | grep -v '\^{}' | sort -V | tail -n 1 || true)"
  if [ -n "${LATEST_ESR}" ]; then
    REPO_URL="${url}"
    RESOLVED_TAG="${LATEST_ESR}"
    echo "[Oxygen] Tag '${REQUESTED_TAG}' not found upstream; resolved latest ESR tag: ${RESOLVED_TAG}"
    break
  fi
done

if [ -z "${REPO_URL}" ]; then
  REPO_URL="https://github.com/mozilla-firefox/firefox.git"
  RESOLVED_TAG="main"
fi

echo "[Oxygen] Fetching Mozilla Gecko baseline (${RESOLVED_TAG}) from ${REPO_URL} into ${TARGET_DIR}..."
if [ -d "${TARGET_DIR}/.git" ]; then
  git -C "${TARGET_DIR}" remote set-url origin "${REPO_URL}"
  git -C "${TARGET_DIR}" fetch --depth=1 origin "${RESOLVED_TAG}"
  git -C "${TARGET_DIR}" checkout -f FETCH_HEAD
else
  git clone --depth=1 --branch "${RESOLVED_TAG}" "${REPO_URL}" "${TARGET_DIR}"
fi
echo "[Oxygen] Gecko baseline (${RESOLVED_TAG}) ready."
