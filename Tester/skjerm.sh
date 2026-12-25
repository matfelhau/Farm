#!/bin/sh
# Spiller gjennom spillet uten vindu og lyd, og tar bilder. Kjør: sh Tester/skjerm.sh (etter Verktoy/bygg.sh)
cd "$(dirname "$0")/.." || exit 1
UE="${UE:-/c/Users/$USERNAME/Epic Games/UE_5.9}"; M="$PWD/Saved/Skjerm"; mkdir -p "$M"; rm -f "$M"/*.png "$M/selvtest.txt"
# uten argument prøves editorutgaven, ellers det ferdige spillet: sh Tester/skjerm.sh ferdig
if [ "$1" = ferdig ]; then set -- "$PWD/Ferdig/Windows/Gaarden.exe"; else set -- "$UE/Engine/Binaries/Win64/UnrealEditor.exe" "$(cygpath -m "$PWD/Gaarden.uproject")" -game "-abslog=$(cygpath -m "$M/logg.txt")"; fi
timeout 170 "$@" -Selvtest "-Bildemappe=$(cygpath -m "$M")" -RenderOffscreen -nosound -unattended -Multiprocess -nosplash -windowed -ResX=1920 -ResY=1080
cat "$M/selvtest.txt" 2>/dev/null || { echo "testen ble ikke ferdig"; grep -E "Error|Fatal|SELVTEST" "$M/logg.txt" | tail -20; exit 1; }
