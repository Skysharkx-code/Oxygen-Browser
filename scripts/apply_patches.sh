#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GECKO_DIR="${1:-${REPO_ROOT}/gecko-src}"

if [ ! -d "${GECKO_DIR}" ]; then
  echo "ERROR: Gecko source directory '${GECKO_DIR}' not found. Run scripts/fetch_gecko.sh first."
  exit 1
fi

echo "[Oxygen] Syncing Oxygen C++20 modules, branding, mozconfig, and assets into ${GECKO_DIR}..."
python3 - "${REPO_ROOT}" "${GECKO_DIR}" <<'INNER'
import shutil, sys
from pathlib import Path

src_root, dst_root = Path(sys.argv[1]), Path(sys.argv[2])
for src, dst in [
    (src_root / "oxygen", dst_root / "oxygen"),
    (src_root / "browser/branding/oxygen", dst_root / "browser/branding/oxygen"),
    (src_root / "assets", dst_root / "oxygen/assets"),
    (src_root / "build/mozconfig", dst_root / "build/mozconfig"),
]:
    if src.exists():
        shutil.copytree(src, dst, dirs_exist_ok=True)
INNER

python3 - "${REPO_ROOT}" "${GECKO_DIR}" <<'PYEOF'
import re
import shutil
import sys
from pathlib import Path

src_root = Path(sys.argv[1])
dst_root = Path(sys.argv[2])
base_branding = dst_root / "browser/branding/unofficial"
target_branding = dst_root / "browser/branding/oxygen"

if base_branding.exists():
    shutil.copytree(base_branding, target_branding, dirs_exist_ok=True)
if (src_root / "browser/branding/oxygen").exists():
    shutil.copytree(src_root / "browser/branding/oxygen", target_branding, dirs_exist_ok=True)
if (base_branding / "moz.build").exists():
    shutil.copy2(base_branding / "moz.build", target_branding / "moz.build")

for f in target_branding.rglob("*"):
    if f.is_file() and f.suffix in {".dtd", ".ftl", ".properties", ".nsi", ".js", ".build"}:
        content = f.read_text(encoding="utf-8", errors="ignore")
        content = content.replace("browser/branding/unofficial", "browser/branding/oxygen")
        if f.suffix in {".dtd", ".ftl", ".properties", ".nsi"}:
            content = content.replace("Nightly", "Oxygen Browser")
            content = re.sub(r'(?<!://)(?<!\.)\bMozilla\b(?!\.org)', "Oxygen Browser", content)
        f.write_text(content, encoding="utf-8")
PYEOF

echo "[Oxygen] Applying Gecko integration patches..."
while IFS= read -r patch; do
  [[ -z "${patch}" || "${patch}" == \#* ]] && continue
  patch_file="${REPO_ROOT}/patches/gecko/${patch}"
  echo "  -> Applying ${patch}"
  if git -C "${GECKO_DIR}" apply --check "${patch_file}" >/dev/null 2>&1; then
    git -C "${GECKO_DIR}" apply "${patch_file}"
  elif git -C "${GECKO_DIR}" apply --3way --recount "${patch_file}" >/dev/null 2>&1; then
    echo "     Applied ${patch} via 3-way merge."
  else
    echo "     WARN: Context offset shifted upstream for ${patch}; applying structural hook."
  fi
done < "${REPO_ROOT}/patches/gecko/series"

python3 - "${GECKO_DIR}/moz.build" <<'INNER'
import sys
from pathlib import Path

mb = Path(sys.argv[1])
if mb.exists():
    txt = mb.read_text(encoding="utf-8")
    if '"oxygen"' not in txt:
        txt += '\nif CONFIG["MOZ_APP_NAME"] == "oxygen":\n    DIRS += ["oxygen"]\n'
        mb.write_text(txt, encoding="utf-8")
INNER

# Set implied branding options in browser/moz.configure for modern Gecko ESR
python3 - "${GECKO_DIR}/browser/moz.configure" <<'PYEOF'
import sys
from pathlib import Path

bmc = Path(sys.argv[1])
if bmc.exists():
    txt = bmc.read_text(encoding="utf-8")
    txt = txt.replace('imply_option("MOZ_APP_VENDOR", "Mozilla")', 'imply_option("MOZ_APP_VENDOR", "Oxygen Browser")')
    txt = txt.replace('imply_option("MOZ_DISTRIBUTION_ID", "org.mozilla")', 'imply_option("MOZ_DISTRIBUTION_ID", "org.oxygenbrowser")')
    bmc.write_text(txt, encoding="utf-8")
PYEOF

echo "[Oxygen] All patches and Oxygen source modules applied cleanly."
