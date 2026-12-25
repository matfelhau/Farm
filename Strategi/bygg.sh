#!/bin/sh
# Bygger The Long Front.exe på Linux med mingw-w64 og zlib. Trenger ikke Unreal: sh bygg.sh <ut-mappe>
set -e; cd "$(dirname "$0")"; UT="${1:-Ferdig}"; mkdir -p "$UT" /tmp/langfront; X=x86_64-w64-mingw32
$X-windres -I Windows Windows/spill.rc -O coff -o /tmp/langfront/spill.o
for f in Kjerne/*.cpp Windows/main.cpp; do $X-g++-posix -std=c++20 -O2 -Wall -Wextra -Wno-misleading-indentation -Wno-missing-field-initializers -c "$f" -o "/tmp/langfront/$(basename "$f" .cpp).o" & done; wait
$X-g++-posix -static -mwindows -s /tmp/langfront/*.o -o "$UT/The Long Front.exe" -lz -lwinmm -lole32 -luuid -lgdi32
