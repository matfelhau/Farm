#!/bin/sh
# Lager det ferdige spillet i Ferdig/Windows. Lagringene ligger i Dokumenter/My Games/Gaarden og røres ikke
cd "$(dirname "$0")/.." || exit 1
UE="${UE:-/c/Users/$USERNAME/Epic Games/UE_5.9}"; P="$(cygpath -w "$PWD")"; mkdir -p Saved
"$UE/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$P\\Gaarden.uproject" -noP4 -platform=Win64 -clientconfig=Shipping -target=Gaarden -build -cook -stage -pak -archive "-archivedirectory=$P\\Ferdig" -nodebuginfo -utf8output -unattended > Saved/pakk.log 2>&1; K=$?
grep -E "error |ERROR|BUILD SUCCESSFUL|BUILD FAILED|MANGLER" Saved/pakk.log | sort -u | tail -20; exit $K
