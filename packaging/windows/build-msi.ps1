# Builds the Windows MSI (custom WiX installer over the staged Qt runtime)
# and a portable ZIP fallback.
#
# Optional signing:
#   $env:WINDOWS_CERTIFICATE       base64-encoded PFX
#   $env:WINDOWS_CERTIFICATE_PWD   PFX password
param(
    [string]$QtPrefix = "C:\Qt\6.8.3\msvc2022_64",
    [string]$BuildDir = "build-release",
    [string]$WixBin = ""
)

$ErrorActionPreference = "Stop"
$Root = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path

if (-not (Test-Path (Join-Path $BuildDir "CMakeCache.txt"))) {
    cmake -S "$Root" -B "$Root\$BuildDir" -G Ninja `
        -DCMAKE_BUILD_TYPE=Release `
        -DCMAKE_PREFIX_PATH=$QtPrefix
}
cmake --build "$Root\$BuildDir" --config Release --target deploy-stage

# Version from the git tag, else PROJECT_VERSION, else 0.2.0.
$ver = if ($env:PROJECT_VERSION) { $env:PROJECT_VERSION } else { "" }
$ver = $ver.Trim()
if ($ver.StartsWith('v')) { $ver = $ver.Substring(1) }
if (-not $ver) {
    $tag = git -C "$Root" describe --tags --abbrev=0 2>$null
    if ($tag) { $ver = $tag.Trim().TrimStart('v') }
}
if (-not $ver) { $ver = "0.2.0" }

$stage = Join-Path $Root "$BuildDir\deploy"
$tmp = Join-Path $Root "$BuildDir\wix"
Remove-Item $tmp -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path $tmp | Out-Null

$candle = Get-Command candle.exe -ErrorAction SilentlyContinue
$light = Get-Command light.exe -ErrorAction SilentlyContinue
$heat = Get-Command heat.exe -ErrorAction SilentlyContinue
if (-not $candle -or -not $light -or -not $heat) {
    throw "WiX Toolset 3.x (candle/light/heat) not found in PATH."
}

$icon = Join-Path $Root "packaging\assets\icon.ico"
$msiName = "My Video Downloader-$ver-win64.msi"
$msi = Join-Path $Root "$BuildDir\$msiName"

# Harvest the staged runtime into a component group.
& heat dir "$stage" -cg BinFiles -gg -scom -sreg -srd -dr INSTALLFOLDER `
    -var var.StageDir -out "$tmp\files.wxs"
if ($LASTEXITCODE -ne 0) { throw "heat failed" }

$wxs = Join-Path $Root "packaging\windows\MyVideoDownloader.wxs"
& candle.exe -arch x64 "-dVersion=$ver" "-dIconPath=$icon" "-dStageDir=$stage" `
    -out "$tmp\\" "$wxs" "$tmp\files.wxs"
if ($LASTEXITCODE -ne 0) { throw "candle failed" }

& light.exe -out "$msi" "$tmp\MyVideoDownloader.wixobj" "$tmp\files.wixobj"
if ($LASTEXITCODE -ne 0) { throw "light failed" }

if ($env:WINDOWS_CERTIFICATE) {
    $pfx = Join-Path $env:TEMP "mvd-cert.pfx"
    [IO.File]::WriteAllBytes($pfx, [Convert]::FromBase64String($env:WINDOWS_CERTIFICATE))
    $timestamp = if ($env:WINDOWS_SIGN_TIMESTAMP) { $env:WINDOWS_SIGN_TIMESTAMP }
                 else { "http://timestamp.digicert.com" }
    & signtool.exe sign /f $pfx /p $env:WINDOWS_CERTIFICATE_PWD /tr $timestamp /fd sha256 $msi
}

# Portable ZIP fallback.
Push-Location "$Root\$BuildDir"
try { cpack -G ZIP -C Release } finally { Pop-Location }

Write-Host "installer: $msi"
