param(
    [string]$GeckoDir = "$PSScriptRoot\..\gecko-src",
    [switch]$BuildPortableZip
)

$ErrorActionPreference = "Stop"
Push-Location $GeckoDir
try {
    python mach package
    python mach installer
} finally {
    Pop-Location
}

$distDir = Join-Path $GeckoDir "obj-oxygen-release\dist"
$instDir = Join-Path $distDir "install\sea"
Write-Host "[Oxygen] Windows NSIS .exe installer generated under: $instDir"

if ($BuildPortableZip) {
    $zipOut = Join-Path $distDir "OxygenBrowser-1.0.0-win64-portable.zip"
    Compress-Archive -Path (Join-Path $distDir "oxygen\*") -DestinationPath $zipOut -Force
    Write-Host "[Oxygen] Windows portable .zip generated: $zipOut"
}
