@echo off
rem Bygger og kjører en regelprøve uten Unreal, for eksempel: Tester\en.bat regler
setlocal
cd /d "%~dp0.."
set M=Saved\Test\%1
if not exist %M% mkdir %M%
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
chcp 65001 >nul
cl /nologo /std:c++20 /O2 /W4 /EHsc /utf-8 /Fo%M%\ /Fe%M%\%1_test.exe Tester\%1_test.cpp Source\Gaarden\Kjerne\*.cpp >%M%\bygg.log 2>&1 || (type %M%\bygg.log & exit /b 2)
findstr /c:"warning C" %M%\bygg.log
%M%\%1_test.exe
