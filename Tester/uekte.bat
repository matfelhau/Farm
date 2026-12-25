@echo off
rem Prøver skjermfilene mot en liksomutgave av Unreal. Finner skrivefeil på sekunder, men erstatter ikke et bygg: Tester\uekte.bat
setlocal
cd /d "%~dp0.."
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
chcp 65001 >nul
node Tester\uekte.js Saved\Uekte >nul || exit /b 2
cl /nologo /Zs /std:c++20 /EHsc /utf-8 /permissive- /w14458 /w14456 /w14457 /external:W0 /external:I Saved\Uekte /ISource\Gaarden Source\Gaarden\*.cpp
