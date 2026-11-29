#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${REPO_ROOT}/build-tests"
mkdir -p "${BUILD_DIR}"

CXX="${CXX:-g++}"
CXXFLAGS="-std=c++20 -O2 -Wall -Wextra -pedantic -I${REPO_ROOT}"
LDFLAGS="-lsqlite3 -lpthread"

CORE_SRCS=(
  "${REPO_ROOT}/oxygen/browser/storage/sqlite_db.cc"
  "${REPO_ROOT}/oxygen/browser/bookmarks/oxygen_bookmarks_store.cc"
  "${REPO_ROOT}/oxygen/browser/history/oxygen_history_store.cc"
  "${REPO_ROOT}/oxygen/browser/downloads/oxygen_download_manager.cc"
  "${REPO_ROOT}/oxygen/browser/net/adblock_engine.cc"
  "${REPO_ROOT}/oxygen/browser/net/oxygen_necko_channel_observer.cc"
  "${REPO_ROOT}/oxygen/browser/privacy/tracker_protection.cc"
  "${REPO_ROOT}/oxygen/browser/security/oxygen_security.cc"
  "${REPO_ROOT}/oxygen/browser/performance/memory_saver.cc"
  "${REPO_ROOT}/oxygen/browser/themes/oxygen_theme_provider.cc"
  "${REPO_ROOT}/oxygen/browser/wallpapers/wallpaper_manager.cc"
  "${REPO_ROOT}/oxygen/browser/extensions/oxygen_webextension_manager.cc"
  "${REPO_ROOT}/oxygen/browser/update/oxygen_update_manager.cc"
  "${REPO_ROOT}/oxygen/browser/ui/views/oxygen_shields_button.cc"
)

for test_src in "${REPO_ROOT}"/tests/unit/test_*.cc; do
  name="$(basename "${test_src}" .cc)"
  echo "[Test] Compiling ${name}..."
  ${CXX} ${CXXFLAGS} "${test_src}" "${CORE_SRCS[@]}" ${LDFLAGS} -o "${BUILD_DIR}/${name}"
  echo "[Test] Running ${name}..."
  "${BUILD_DIR}/${name}"
done

echo "[Test] ALL OXYGEN C++20 TEST SUITES PASSED."
