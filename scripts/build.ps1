param(
    [string]$GeckoDir = "$PSScriptRoot\..\gecko-src",
    [string]$Mozconfig = "windows-x64.mozconfig"
)

$ErrorActionPreference = "Stop"
$env:MOZCONFIG = Join-Path $GeckoDir "build\mozconfig\$Mozconfig"
Write-Host "[Oxygen] Building Oxygen Browser v1.0.0 on Windows x64..."
Push-Location $GeckoDir
try {
    python mach build
    python mach package
} finally {
    Pop-Location
}
Write-Host "[Oxygen] Windows build & package completed."
