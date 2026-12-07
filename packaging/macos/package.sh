#!/usr/bin/env bash
# Build, sign, notarize and package the macOS release.
#
# Required environment:
#   MACOS_CERTIFICATE       base64-encoded .p12 developer ID application cert
#   MACOS_CERTIFICATE_PWD   certificate password
#   MACOS_NOTARY_ISSUER_ID  App Store Connect API issuer id
#   MACOS_NOTARY_KEY_ID     App Store Connect API key id
#   MACOS_NOTARY_KEY        path to the .p8 API key
# Optional:
#   MACOS_SIGN_IDENTITY    signing identity (default "Developer ID Application")
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="$ROOT/build-release"
QT_DIR="${QT_DIR:-$ROOT/../Qt}"
APP_NAME="My Video Downloader"
VER="${PROJECT_VERSION#v}"
ARCH="${MACOS_ARCH:-$(uname -m)}"
DMG_NAME="My-Video-Downloader-${VER:-0.2.0}-macos-${ARCH}.dmg"

AGLOPT=()
if [[ -n "${MVD_AGL_LIB:-}" && -f "${MVD_AGL_LIB}" ]]; then
  AGLOPT=(-DWrapOpenGL_AGL="${MVD_AGL_LIB}")
fi

cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -G Ninja "${AGLOPT[@]}"
cmake --build "$BUILD"

APP="$BUILD/my-video-downloader.app"
MACDEPLOYQT="$(find "$QT_DIR" -name macdeployqt -type f | head -n1)"
if [[ -z "$MACDEPLOYQT" ]]; then
  echo "macdeployqt not found; set QT_DIR" >&2
  exit 1
fi
"$MACDEPLOYQT" "$APP" -always-overwrite

IDENTITY="${MACOS_SIGN_IDENTITY:-}"
if [[ -n "$IDENTITY" ]]; then
  codesign --force --deep --options runtime --entitlements "$ROOT/packaging/macos/entitlements.plist" \
    --sign "$IDENTITY" "$APP"
else
  echo "No signing identity configured — skipping codesign."
fi

TMP_DMG="$(mktemp -d)/tmp.dmg"
hdiutil create -volname "$APP_NAME" -srcfolder "$APP" -ov -format UDRW "$TMP_DMG"
MOUNT="$(hdiutil attach -readwrite -noverify "$TMP_DMG" | grep -o '/Volumes/.*' | head -n1)"
hdiutil detach "$MOUNT"
hdiutil convert "$TMP_DMG" -format UDZO -o "$ROOT/$DMG_NAME"

if [[ -n "${MACOS_NOTARY_ISSUER_ID:-}" && -n "${MACOS_NOTARY_KEY_ID:-}" && -n "${MACOS_NOTARY_KEY:-}" ]]; then
  xcrun notarytool submit "$ROOT/$DMG_NAME" \
    --issuer "$MACOS_NOTARY_ISSUER_ID" --key-id "$MACOS_NOTARY_KEY_ID" \
    --key "$MACOS_NOTARY_KEY" --wait
  xcrun stapler staple "$APP"
fi

echo "Built $ROOT/$DMG_NAME"
