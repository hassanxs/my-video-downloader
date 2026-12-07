# Packaging

My Video Downloader ships as:

| Platform | Package(s) |
|---|---|
| Windows  | MSI (WiX), ZIP |
| macOS    | DMG, TGZ (signed + notarized when secrets are present) |
| Linux    | DEB, RPM, TGZ, AppImage, Flatpak |

All installers bundle the Qt runtime (`windeployqt` / `macdeployqt`) so the
user does not need Qt installed.

## Icons

Raster icons are committed in `assets/` (`icon-16.png` … `icon-256.png`,
`icon.ico`). Regenerate them on Windows with:

```powershell
pwsh -File packaging/windows/make-icons.ps1
```

macOS `AppIcon.icns` is produced from those PNGs by
`packaging/macos/make-icns.sh`.

## Windows

Requirements: WiX Toolset 3.x, Qt 6.8 MSVC, CMake/Ninja, a Release build.

```powershell
choco install wixtoolset -y
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\msvc2022_64
./packaging/windows/build-msi.ps1 -BuildDir build-release
```

Optional code signing (SmartScreen):

```powershell
$env:WINDOWS_CERTIFICATE = "<base64 PFX>"
$env:WINDOWS_CERTIFICATE_PWD = "<password>"
./packaging/windows/build-msi.ps1 -BuildDir build-release
```

The MSI GUIDs are fixed in `CMakeLists.txt` so upgrades replace prior versions.

## macOS

Requirements: Xcode CLT, Qt 6.8 clang_64, `macdeployqt`, a Developer ID
Application certificate.

```bash
export QT_DIR=/path/to/Qt/6.8.0/macos
./packaging/macos/package.sh
```

Signing identity defaults to `Developer ID Application`; override with
`MACOS_SIGN_IDENTITY`. Notarization runs automatically when
`MACOS_NOTARY_ISSUER_ID`, `MACOS_NOTARY_KEY_ID` and `MACOS_NOTARY_KEY`
(App Store Connect API key) are set; the script otherwise leaves an unsigned
DMG. Entitlements disable the sandbox (network + file access are needed).

## Linux

DEB/RPM/TGZ are small by design: they depend on the distribution's Qt 6.8
packages (declared in `CPACK_DEBIAN_PACKAGE_DEPENDS` /
`CPACK_RPM_PACKAGE_REQUIRES`) and contain only the app + desktop/icon files.
The **AppImage** is the self-contained option and bundles the whole Qt runtime.

### DEB / RPM / TGZ (CPack)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target package
```

### AppImage

CI builds it with `linuxdeployqt`; locally:

```bash
sudo apt install binutils curl   # linuxdeployqt/appimagetool downloaded separately
./packaging/linux/build-appimage.sh
```

`linuxdeployqt` and `appimagetool` are used when available; otherwise the
script leaves a ready AppDir for `appimagetool`.

### Arch

```bash
cd packaging/linux && makepkg -si
```

### Flatpak

```bash
flatpak-builder --repo=repo build packaging/linux/flatpak/hassanxs.myvideodownloader.yml
flatpak build-bundle repo my-video-downloader.flatpak hassanxs.myvideodownloader
```

Publishing to Flathub uses a separate repository that references this manifest.

## GitHub Releases

Tagging `v*` runs `.github/workflows/release.yml`, which builds all three OSes,
applies signing/notarization when the corresponding secrets exist, and opens a
draft release with the artifacts attached.

Secrets used:

| Secret | Purpose |
|---|---|
| `WINDOWS_CERTIFICATE`, `WINDOWS_CERTIFICATE_PWD` | Authenticode signing (PFX) |
| `MACOS_CERTIFICATE`, `MACOS_CERTIFICATE_PWD` | Developer ID .p12 import |
| `MACOS_SIGN_IDENTITY` | Signing identity name |
| `MACOS_NOTARY_ISSUER_ID`, `MACOS_NOTARY_KEY_ID`, `MACOS_NOTARY_KEY` | `notarytool` API key |
