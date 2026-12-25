# Gården (working title)

A cosy top-down 2D farming game in pixel art, made with Unreal Engine 5.9.

- `Source/Gaarden/Kjerne` – all rules in plain C++, without Unreal
- `Source/Gaarden` – screen, input and sound
- `Verktoy` – the drawing tools (Node.js) that make every picture. Run `node Verktoy/ark.js` and `node Verktoy/kart.js`
- `Tester` – `Tester\en.bat regler`, `spiller`, `lyd`, and `sh Tester/skjerm.sh` after a build
- `sh Verktoy/bygg.sh` builds for the editor, `sh Verktoy/pakk.sh` makes the finished game in `Ferdig/Windows`
