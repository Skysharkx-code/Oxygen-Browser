#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
VERSION="1.0.0"
ARCH="x86_64"
TOPDIR="${REPO_ROOT}/build-rpm"

rm -rf "${TOPDIR}"
mkdir -p "${TOPDIR}"/{BUILD,RPMS,SOURCES,SPECS,SRPMS}

cp "${REPO_ROOT}/packaging/linux/oxygen-browser.spec" "${TOPDIR}/SPECS/"
cp "${REPO_ROOT}/packaging/linux/oxygen-browser.desktop" "${TOPDIR}/SOURCES/"
if [ -f "${REPO_ROOT}/assets/icons/oxygen-256.png" ]; then
  cp "${REPO_ROOT}/assets/icons/oxygen-256.png" "${TOPDIR}/SOURCES/"
fi

if [ -d "${REPO_ROOT}/gecko-src/obj-oxygen-release/dist/oxygen" ]; then
  cp -a "${REPO_ROOT}/gecko-src/obj-oxygen-release/dist/oxygen" "${TOPDIR}/SOURCES/"
else
  mkdir -p "${TOPDIR}/SOURCES/oxygen"
fi

rpmbuild --define "_topdir ${TOPDIR}" -bb "${TOPDIR}/SPECS/oxygen-browser.spec"
echo "[Oxygen] Built RPM package(s) in ${TOPDIR}/RPMS/${ARCH}/"
