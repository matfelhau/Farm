# The Long Front (working title)

A small strategy game demo in pixel art: the real world, 174 countries, real-time war with pause. Everything in plain C++, one .exe, no engine.

- `Kjerne` – rules (`Verden`), map (`Kart`), drawing (`Lerret`), screen and input (`Spill`), sound (`Lyd`). Knows nothing about Windows
- `Windows` – window, mouse, keys, sound output, saving (`Documents/My Games/The Long Front`)
- `Data` – baked map. Made by `Verktoy/bak_kart.py` and `Verktoy/bak_flagg.py`
- `sh bygg.sh <folder>` builds the .exe on Linux with mingw-w64
- Tests, from this folder: `g++ -std=c++20 -O2 Kjerne/Verden.cpp Tester/regler_test.cpp -o /tmp/r && /tmp/r` and `g++ -std=c++20 -O2 Kjerne/*.cpp Tester/skjerm_test.cpp -lz -o /tmp/s && /tmp/s <picture folder>`

Sources: borders, cities, lakes and rivers from Natural Earth (public domain). Heights from Terrain Tiles on AWS (Mapzen). Flags from flag-icons (MIT, Copyright (c) 2013 Panayiotis Lipiridis). Provinces are generated from real regions, merged and split to a playable size.
