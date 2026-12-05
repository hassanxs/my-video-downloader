# Builds the Windows MSI (and ZIP fallback) for My Video Downloader.
#
# Optional signing:
#   $env:WINDOWS_CERTIFICATE       base64-encoded PFX
#   $env:WINDOWS_CERTIFICATE_PWD   PFX password
#   $env:WINDOWS_SIGN_TIMESTAMP    RFC-3161 timestamp URL (default DigiCert)
param(
    [string]$QtPrefix = "C:\Qt\6.8.3\msvc2022_64",
    [string]$BuildDir = "build-release"
)

$ErrorActionPreference = "Stop"
$Root = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path

if (-not (Test-Path (Join-Path $BuildDir "CMakeCache.txt"))) {
    cmake -S "$Root" -B "$Root\$BuildDir" -G Ninja `
        -DCMAKE_BUILD_TYPE=Release `
        -DCMAKE_PREFIX_PATH=$QtPrefix
}
cmake --build "$Root\$BuildDir" --config Release

# Deploy the Qt runtime next to the exe so the MSI is self-contained.
cmake --build "$Root\$BuildDir" --config Release --target deploy

$Exe = Join-Path $Root "$BuildDir\my-video-downloader.exe"

if ($env:WINDOWS_CERTIFICATE) {
    $pfx = Join-Path $env:TEMP "mvd-cert.pfx"
    [IO.File]::WriteAllBytes($pfx, [Convert]::FromBase64String($env:WINDOWS_CERTIFICATE))
    $timestamp = if ($env:WINDOWS_SIGN_TIMESTAMP) { $env:WINDOWS_SIGN_TIMESTAMP }
                 else { "http://timestamp.digicert.com" }
    & signtool.exe sign /f $pfx /p $env:WINDOWS_CERTIFICATE_PWD /tr $timestamp /fd sha256 $Exe
}

Push-Location "$Root\$BuildDir"
try {
    cpack -G WIX -C Release
    cpack -G ZIP -C Release
}
finally {
    Pop-Location
}

Get-ChildItem "$Root\$BuildDir" -Filter *.msi | ForEach-Object { Write-Host "installer: $($_.FullName)" }
