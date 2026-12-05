#!/usr/bin/env bash
# Builds an AppImage. Requires either linuxdeployqt (preferred) or produces an
# AppDir you can hand to appimagetool yourself.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="$ROOT/build-release-linux"
APPDIR="$ROOT/AppDir"
ARCH="$(uname -m)"

rm -rf "$APPDIR"
mkdir -p "$APPDIR/usr/bin" "$APPDIR/usr/share/applications" \
         "$APPDIR/usr/share/icons/hicolor/256x256/apps" \
         "$APPDIR/usr/share/metainfo"

cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/usr -G Ninja
cmake --build "$BUILD"
DESTDIR="$APPDIR" cmake --install "$BUILD"

cp "$ROOT/packaging/linux/my-video-downloader.desktop" "$APPDIR/usr/share/applications/"
cp "$ROOT/packaging/linux/hassanxs.myvideodownloader.metainfo.xml" "$APPDIR/usr/share/metainfo/"
cp "$ROOT/packaging/assets/icon-256.png" "$APPDIR/usr/share/icons/hicolor/256x256/apps/my-video-downloader.png"
cp "$ROOT/packaging/assets/icon-256.png" "$APPDIR/my-video-downloader.png"

if command -v linuxdeployqt >/dev/null 2>&1; then
  linuxdeployqt "$APPDIR/usr/share/applications/my-video-downloader.desktop" \
    -appimage -no-translations -qmlimport="$ROOT/qml"
fi

if command -v appimagetool >/dev/null 2>&1; then
  appimagetool "$APPDIR" "$ROOT/My-Video-Downloader-${PROJECT_VERSION:-0.1.0}-$ARCH.AppImage"
  echo "Built $ROOT/My-Video-Downloader-${PROJECT_VERSION:-0.1.0}-$ARCH.AppImage"
else
  echo "appimagetool not found; AppDir is ready at $APPDIR" >&2
fi
