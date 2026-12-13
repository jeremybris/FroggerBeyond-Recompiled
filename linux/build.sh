#!/bin/sh
# builds the Linux version into out/linux (see linux/README.md); CC and CXX pick another clang, e.g. CC=clang-19 CXX=clang++-19
set -e
cd "$(dirname "$0")/.."
cmake -S linux -B out/linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER="${CC:-clang}" -DCMAKE_CXX_COMPILER="${CXX:-clang++}" "$@"
cmake --build out/linux
echo "Built out/linux/FroggerBeyond"
