#!/usr/bin/env bash
set -euo pipefail

VERSION="1.0.0"
ARCH="amd64"
PKG_DIR="oxygen-browser_${VERSION}_${ARCH}"

rm -rf "${PKG_DIR}"
mkdir -p "${PKG_DIR}/DEBIAN"
mkdir -p "${PKG_DIR}/opt/oxygen-browser"
mkdir -p "${PKG_DIR}/usr/bin"
mkdir -p "${PKG_DIR}/usr/share/applications"
mkdir -p "${PKG_DIR}/usr/share/icons/hicolor/256x256/apps"

cat > "${PKG_DIR}/DEBIAN/control" <<EOF
Package: oxygen-browser
Version: ${VERSION}
Section: web
Priority: optional
Architecture: ${ARCH}
Depends: libgtk-3-0, libdbus-glib-1-2, libasound2, libsqlite3-0
Maintainer: Oxygen Browser Project <dev@oxygenbrowser.org>
Description: Oxygen Browser (Gecko Engine)
 Lightweight, privacy-first web browser built on Mozilla Gecko with built-in
 Oxygen Shields ad/tracker blocking, fingerprint defense, and Memory Saver.
EOF

if [ -d "obj-oxygen-release/dist/oxygen" ]; then
  cp -a obj-oxygen-release/dist/oxygen/* "${PKG_DIR}/opt/oxygen-browser/"
fi
ln -sf /opt/oxygen-browser/oxygen "${PKG_DIR}/usr/bin/oxygen-browser"
cp packaging/linux/oxygen-browser.desktop "${PKG_DIR}/usr/share/applications/"
cp assets/icons/oxygen-256.png "${PKG_DIR}/usr/share/icons/hicolor/256x256/apps/oxygen-browser.png"

dpkg-deb --build "${PKG_DIR}"
echo "[Oxygen] Built ${PKG_DIR}.deb"
