#!/usr/bin/env bash
# Builds AppIcon.icns from the committed PNG assets.
set -euo pipefail

ASSETS="$(cd "$(dirname "$0")/../assets" && pwd)"
TMP="$(mktemp -d)"
ICONSET="$TMP/AppIcon.iconset"
mkdir -p "$ICONSET"

for entry in "16x16:16" "32x32:32" "64x64:64" "128x128:128" "256x256:256"; do
  name="${entry%%:*}"
  size="${entry##*:}"
  sips -z "$size" "$size" "$ASSETS/icon-$size.png" --out "$ICONSET/icon_${name}.png" >/dev/null
done
cp "$ASSETS/icon-256.png" "$ICONSET/icon_512x512.png" 2>/dev/null || true

iconutil -c icns "$ICONSET" -o "$ASSETS/AppIcon.icns"
echo "wrote $ASSETS/AppIcon.icns"
