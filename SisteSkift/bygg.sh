#!/bin/sh
# Bygger Last Shift.exe på Linux med mingw-w64 og zlib. Trenger ikke Unreal: sh bygg.sh <ut-mappe>
set -e; cd "$(dirname "$0")"; UT="${1:-Ferdig}"; mkdir -p "$UT" /tmp/skiftwin; X=x86_64-w64-mingw32
$X-windres -I Windows Windows/spill.rc -O coff -o /tmp/skiftwin/spill.o
for f in Kjerne/*.cpp Windows/main.cpp; do $X-g++-posix -std=c++20 -O3 -Wall -Wextra -Wno-misleading-indentation -Wno-missing-field-initializers -Wno-switch -Wno-dangling-reference -c "$f" -o "/tmp/skiftwin/$(basename "$f" .cpp).o" & done; wait
$X-g++-posix -static -mwindows -s /tmp/skiftwin/*.o -o "$UT/Last Shift.exe" -lz -lwinmm -lole32 -luuid -lgdi32
