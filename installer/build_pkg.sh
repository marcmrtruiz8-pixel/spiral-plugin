#!/bin/bash
# Builds dist/Spiral.pkg from the compiled plugins (runs on the macOS CI runner).
# Usage: installer/build_pkg.sh <path/to/Spiral.component> <path/to/Spiral.vst3> <version>
set -euo pipefail

AU="$1"; VST3="$2"; VERSION="$3"
HERE="$(cd "$(dirname "$0")" && pwd)"
WORK="$(mktemp -d)"
OUT="${OUT_DIR:-dist}"
mkdir -p "$OUT"

ROOT="$WORK/root"
mkdir -p "$ROOT/Library/Audio/Plug-Ins/Components" "$ROOT/Library/Audio/Plug-Ins/VST3" "$ROOT/Applications/Spiral"
ditto "$AU"   "$ROOT/Library/Audio/Plug-Ins/Components/Spiral.component"
ditto "$VST3" "$ROOT/Library/Audio/Plug-Ins/VST3/Spiral.vst3"

# Uninstaller app, compiled from AppleScript
osacompile -o "$ROOT/Applications/Spiral/Uninstall Spiral.app" "$HERE/uninstall.applescript"
codesign --force --sign - "$ROOT/Applications/Spiral/Uninstall Spiral.app"

# Never let Installer "relocate" the bundles to an older copy found elsewhere on disk.
pkgbuild --analyze --root "$ROOT" "$WORK/components.plist"
i=0
while /usr/libexec/PlistBuddy -c "Print :$i" "$WORK/components.plist" >/dev/null 2>&1; do
  /usr/libexec/PlistBuddy -c "Set :$i:BundleIsRelocatable false" "$WORK/components.plist"
  /usr/libexec/PlistBuddy -c "Set :$i:BundleOverwriteAction upgrade" "$WORK/components.plist" 2>/dev/null || true
  i=$((i+1))
done
echo "bundles in payload: $i"

chmod +x "$HERE/scripts/postinstall"
pkgbuild --root "$ROOT" \
         --component-plist "$WORK/components.plist" \
         --identifier com.marc.spiral.plugins \
         --version "$VERSION" \
         --scripts "$HERE/scripts" \
         --install-location / \
         "$WORK/Spiral-plugins.pkg"

mkdir -p "$WORK/resources"
for f in "$HERE"/resources/*.html; do sed "s/@VERSION@/$VERSION/g" "$f" > "$WORK/resources/$(basename "$f")"; done
sed "s/@VERSION@/$VERSION/g" "$HERE/distribution.xml" > "$WORK/distribution.xml"

productbuild --distribution "$WORK/distribution.xml" \
             --resources "$WORK/resources" \
             --package-path "$WORK" \
             "$OUT/Spiral.pkg"

pkgutil --payload-files "$OUT/Spiral.pkg" | head -40
ls -l "$OUT/Spiral.pkg"
