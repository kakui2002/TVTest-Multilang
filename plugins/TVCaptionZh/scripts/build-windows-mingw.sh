#!/bin/sh
# Cross-compile the Windows x64 plugin with MinGW-w64.
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
build=${1:-"$root/build-mingw"}
cmake -S "$root" -B "$build" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$root/cmake/mingw-w64-x86_64.cmake"
cmake --build "$build" -j
x86_64-w64-mingw32-strip -s "$build/TVCaptionZh.tvtp"
mkdir -p "$root/dist"
cp "$build/TVCaptionZh.tvtp" "$root/dist/TVCaptionZh.tvtp"
echo "wrote $root/dist/TVCaptionZh.tvtp"
