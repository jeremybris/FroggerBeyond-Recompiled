#!/bin/sh
# packs the Linux build for a release: linux/release.sh 0.1.0 writes FroggerBeyond-v0.1.0-Linux-x64.tar.gz
set -e
cd "$(dirname "$0")/.."
[ -n "$1" ] || { echo "Usage: linux/release.sh <version>, for example linux/release.sh 0.1.0"; exit 1; }
[ -x out/linux/FroggerBeyond ] || linux/build.sh
NAME="FroggerBeyond-v$1-Linux-x64"
# no folder around the files: recomplauncher.json is at the top of the archive, where RecompLauncher reads it
PKG="out/linux/release/pkg"
rm -rf out/linux/release
# an empty assets folder beside the program, where the game (files or .iso) goes
mkdir -p "$PKG/assets" "$PKG/textures"
cp out/linux/FroggerBeyond "$PKG/"
strip "$PKG/FroggerBeyond"
cp -r textures/replace "$PKG/textures/"
cp recomplauncher.json README.md sdk/THIRD_PARTY.txt "$PKG/"
cp linux/README.md "$PKG/README-Linux.md"
(cd "$PKG" && tar -czf "../../../../$NAME.tar.gz" *)
echo "Wrote $NAME.tar.gz"
