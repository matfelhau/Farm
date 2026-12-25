#!/bin/sh
# Bygger Gaarden for Unreal-editoren. UE kan settes til en annen mappe
cd "$(dirname "$0")/.." || exit 1
UE="${UE:-/c/Users/$USERNAME/Epic Games/UE_5.9}"; mkdir -p Saved
"$UE/Engine/Build/BatchFiles/Build.bat" GaardenEditor Win64 Development "-Project=$(cygpath -w "$PWD/Gaarden.uproject")" -WaitMutex -NoHotReloadFromIDE > Saved/bygg.log 2>&1; K=$?
grep -E "error |error:|Result:" Saved/bygg.log | sort -u | head -40; exit $K
