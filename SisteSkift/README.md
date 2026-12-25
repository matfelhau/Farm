# Siste skift (Last Shift)

Liten prøve på et ranspill sett ovenfra: ett strøk, tre våpen, butikker og en bank, politi og et skjulested. Ren C++20, uten Unreal. Tegningene og kartet lages av Node-skriptene i `Verktoy/`.

- `Kjerne/`: regler (`Verden`), kart (`Kart`), tegning (`Lerret`, `Spill`) og lyd (`Lyd`)
- `Windows/`: vinduet, tastatur, mus og lagring (Dokumenter\My Games\Last Shift)
- `Verktoy/`: `node bak.js` lager `Data/*.bin`, `node ikon.js` lager ikonet
- `Tester/`: `sh bygg_test.sh regler_test`, `sh bygg_test.sh skjerm_test <mappe>`, `sh bygg_test.sh balanse 16`
- `sh bygg.sh <ut-mappe>` bygger `Last Shift.exe` på Linux med mingw-w64 og zlib

Under Wine i skyen: start med `env -i HOME=$HOME PATH=$PATH`, ellers krasjer Wine selv.

Styring: WASD gå, mus sikt og skyt, Shift huk, Space rull, E hold for å lete, rane, åpne og dra, F rop, R lad, H bandasje, Q gjem eller trekk våpen, M kart, Esc meny.
