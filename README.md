# Oxygen Browser 1.0.0 (Mozilla Gecko / Firefox ESR 153.8.0)

Privacy-first desktop web browser built on Mozilla Gecko (`FIREFOX_153_8_0esr_RELEASE`) with built-in **Oxygen Shields** ad & tracker blocking, fingerprint defense, HTTPS-Only enforcement, SQLite bookmarks/history/downloads storage, and inactive-tab **Memory Saver**.

## Quick Start: Automated Build via GitHub Actions (`.exe`, `.zip`, `.rpm`, `.deb`, `.AppImage`)

1. Push this repository to GitHub.
2. Create and push a release tag:
   ```bash
   git tag v1.0.0
   git push origin v1.0.0
   ```
3. Wait for the **Release Oxygen Browser** workflow in **Actions** to finish.
4. Download ready-to-install packages from **Releases -> v1.0.0**:
   - `OxygenBrowser-1.0.0-win64-installer.exe` (Windows installer)
   - `OxygenBrowser-1.0.0-win64-portable.zip` (Windows portable build)
   - `oxygen-browser-1.0.0-1.x86_64.rpm` (Fedora / RHEL / openSUSE / ALT Linux)
   - `oxygen-browser_1.0.0_amd64.deb` (Ubuntu / Debian)
   - `OxygenBrowser-1.0.0-x86_64.AppImage` (Universal Linux)

## Local Build Instructions

### Linux
```bash
bash scripts/fetch_gecko.sh FIREFOX_153_8_0esr_RELEASE gecko-src
bash scripts/apply_patches.sh gecko-src
bash scripts/build.sh gecko-src linux-x64
bash scripts/package.sh gecko-src
bash packaging/linux/build-rpm.sh
```

### Windows (PowerShell + MozillaBuild + Visual Studio)
```powershell
bash scripts/fetch_gecko.sh FIREFOX_153_8_0esr_RELEASE gecko-src
bash scripts/apply_patches.sh gecko-src
./scripts/build.ps1
./scripts/package.ps1 -BuildPortableZip
```
