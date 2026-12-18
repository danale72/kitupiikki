#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILDIR=build-linux-qt6
QMAKE=~/Qt/6.12.0/gcc_64/bin/qmake

DISTDIR="$ROOT/../dist"
VERSION=6.0.1
LIBSSLPATH=/usr/lib/x86_64-linux-gnu/libssl.so.3
LIBCRYPTOPATH=/usr/lib/x86_64-linux-gnu/libcrypto.so.3

# Expect pinned linuxdeploy AppImages on disk (do not download+exec here).
# Checksums and release tags: tools/linuxdeploy.README.md
LINUXDEPLOY="${LINUXDEPLOY:-$DISTDIR/linuxdeploy-x86_64.AppImage}"
LINUXDEPLOY_PLUGIN_QT="${LINUXDEPLOY_PLUGIN_QT:-$DISTDIR/linuxdeploy-plugin-qt-x86_64.AppImage}"

export PATH="$(dirname "$QMAKE"):$PATH"

if [[ ! -x "$LINUXDEPLOY" || ! -x "$LINUXDEPLOY_PLUGIN_QT" ]]; then
  cat <<EOF >&2
Missing linuxdeploy tools.
Place pinned AppImages at:
  $LINUXDEPLOY
  $LINUXDEPLOY_PLUGIN_QT
See tools/linuxdeploy.README.md for versions and SHA-256 checksums.
EOF
  exit 1
fi

if command -v sha256sum >/dev/null 2>&1; then
  (
    cd "$(dirname "$LINUXDEPLOY")"
    sha256sum -c "$ROOT/tools/linuxdeploy.sha256"
  )
fi

rm -rf "$BUILDIR"
meson setup "$BUILDIR" --buildtype=release
meson compile -C "$BUILDIR"
cd "$BUILDIR"

"$LINUXDEPLOY" --appdir AppDir -e kiswaspg -i ../kitsas.png -d ../kitsas.desktop \
    -l "$LIBSSLPATH" \
    -l "$LIBCRYPTOPATH"

"$LINUXDEPLOY_PLUGIN_QT" --appdir AppDir \
    --exclude-library libqsqlmimer.so \
    --exclude-library libqsqlodbc.so \
    --exclude-library libqsqlmysql.so \
    --exclude-library libqsqloci.so \
    --exclude-library libqsqlibase.so

"$LINUXDEPLOY" --appdir AppDir --output appimage

mkdir -p "$DISTDIR"
cp Kitsas*.AppImage "$DISTDIR/Kitsas-$VERSION-x86_64.AppImage"
