#!/usr/bin/env bash
set -euo pipefail

APPDIR="${1:-AppDir}"
OUTDIR="${2:-dist}"

if [ ! -x "$APPDIR/usr/bin/BloxBack" ]; then
    echo "BloxBack binary not found in $APPDIR/usr/bin" >&2
    exit 1
fi

mkdir -p "$OUTDIR" "$APPDIR/DEBIAN"

rm -f "$APPDIR/AppRun" "$APPDIR/bloxback.desktop" "$APPDIR/bloxback.png" "$APPDIR/.DirIcon" 2>/dev/null || true
rm -rf "$APPDIR/DEBIAN"
mkdir -p "$APPDIR/DEBIAN"

INSTALLED_SIZE="$(du -sk "$APPDIR/usr" | cut -f1)"

cat > "$APPDIR/DEBIAN/control" <<EOF
Package: bloxback-client
Version: 1.0.2
Section: games
Priority: optional
Architecture: amd64
Installed-Size: $INSTALLED_SIZE
Maintainer: BloxBackClient <sen1x@inbox.ru>
Homepage: https://github.com/BloxBackClient
Depends: libc6 (>= 2.35), libstdc++6, libgcc-s1, libxcb-cursor0, libxkbcommon0, libxkbcommon-x11-0, libgl1, libegl1, libfontconfig1, libfreetype6, libharfbuzz0b, libpng16-16, libjpeg8 | libjpeg-turbo8, libdbus-1-3, libglib2.0-0, zlib1g, libxcb1, libxcb-icccm4, libxcb-image0, libxcb-keysyms1, libxcb-randr0, libxcb-render-util0, libxcb-shape0, libxcb-xinerama0, libxcb-xkb1
Description: BloxBack client (BUILD v1.0.2)
 Independent social game client with a classic-inspired interface.
 Search places and friends, vote on places, play the bundled test and
 demo places on the embedded BloxBack Engine, customise the profile and
 theme. Built with C++/Qt, no WebView.
EOF

dpkg-deb --build --root-owner-group "$APPDIR" "$OUTDIR/bloxback-client_1.0.2_amd64.deb"
