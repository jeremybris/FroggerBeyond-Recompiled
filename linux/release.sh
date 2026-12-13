#!/bin/sh
# packs the Linux build for a release: linux/release.sh 0.1.0 writes FroggerBeyond-v0.1.0-Linux-x64.tar.gz
set -e
cd "$(dirname "$0")/.."
[ -n "$1" ] || { echo "Usage: linux/release.sh <version>, for example linux/release.sh 0.1.0"; exit 1; }
[ -x out/linux/FroggerBeyond ] || linux/build.sh
NAME="FroggerBeyond-v$1-Linux-x64"
PKG="out/linux/release/FroggerBeyond"
rm -rf out/linux/release
# an empty assets folder beside the program, where the game (files or .iso) goes
mkdir -p "$PKG/assets" "$PKG/textures"
cp out/linux/FroggerBeyond "$PKG/"
strip "$PKG/FroggerBeyond"
cp -r textures/replace "$PKG/textures/"
cp README.md sdk/THIRD_PARTY.txt "$PKG/"
cp linux/README.md "$PKG/README-Linux.md"
tar -C out/linux/release -czf "$NAME.tar.gz" FroggerBeyond
echo "Wrote $NAME.tar.gz"
