#!/usr/bin/env bash
# Mirror-<version>-macOS.pkg from dist/. Bundles get an ad-hoc signature, or a real one with DEV_ID_APP / DEV_ID_INSTALLER.
set -euo pipefail
VERSION="$1"; DIST="$2"; OUT="$3"; WORK="$(mktemp -d)"; mkdir -p "$OUT"
part () {   # id, bundle, install location
  mkdir -p "$WORK/$1"; cp -R "$2" "$WORK/$1/"
  if [ -n "${DEV_ID_APP:-}" ]; then codesign --force --deep --timestamp --options runtime -s "$DEV_ID_APP" "$WORK/$1/$(basename "$2")"; else codesign --force --deep -s - "$WORK/$1/$(basename "$2")"; fi
  pkgbuild --root "$WORK/$1" --identifier "com.fybelaudio.mirror.$1" --version "$VERSION" --install-location "$3" "$WORK/$1.pkg"
}
part vst3 "$DIST/VST3/Mirror.vst3" "/Library/Audio/Plug-Ins/VST3"
part au   "$DIST/AU/Mirror.component" "/Library/Audio/Plug-Ins/Components"
part clap "$DIST/CLAP/Mirror.clap" "/Library/Audio/Plug-Ins/CLAP"
cat > "$WORK/distribution.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>Mirror $VERSION</title>
  <options customize="always" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <choices-outline><line choice="vst3"/><line choice="au"/><line choice="clap"/></choices-outline>
  <choice id="vst3" title="VST3"><pkg-ref id="com.fybelaudio.mirror.vst3"/></choice>
  <choice id="au" title="Audio Unit"><pkg-ref id="com.fybelaudio.mirror.au"/></choice>
  <choice id="clap" title="CLAP"><pkg-ref id="com.fybelaudio.mirror.clap"/></choice>
  <pkg-ref id="com.fybelaudio.mirror.vst3">vst3.pkg</pkg-ref>
  <pkg-ref id="com.fybelaudio.mirror.au">au.pkg</pkg-ref>
  <pkg-ref id="com.fybelaudio.mirror.clap">clap.pkg</pkg-ref>
</installer-gui-script>
XML
SIGN=(); if [ -n "${DEV_ID_INSTALLER:-}" ]; then SIGN=(--sign "$DEV_ID_INSTALLER"); fi
productbuild --distribution "$WORK/distribution.xml" --package-path "$WORK" ${SIGN[@]+"${SIGN[@]}"} "$OUT/Mirror-$VERSION-macOS.pkg"
