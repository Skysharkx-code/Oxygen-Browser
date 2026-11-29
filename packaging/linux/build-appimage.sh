#!/usr/bin/env bash
set -euo pipefail

APPDIR="OxygenBrowser.AppDir"
rm -rf "${APPDIR}"
mkdir -p "${APPDIR}/usr/bin"
mkdir -p "${APPDIR}/usr/share/icons/hicolor/256x256/apps"

if [ -d "obj-oxygen-release/dist/oxygen" ]; then
  cp -a obj-oxygen-release/dist/oxygen/* "${APPDIR}/usr/bin/"
fi
cp packaging/linux/oxygen-browser.desktop "${APPDIR}/"
cp assets/icons/oxygen-256.png "${APPDIR}/oxygen-browser.png"

cat > "${APPDIR}/AppRun" <<'EOF'
#!/usr/bin/env bash
HERE="$(dirname "$(readlink -f "${0}")")"
exec "${HERE}/usr/bin/oxygen" "$@"
EOF
chmod +x "${APPDIR}/AppRun"
echo "[Oxygen] Prepared ${APPDIR} for appimagetool."
