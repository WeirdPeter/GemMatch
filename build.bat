@echo off
cd /d "%~dp0"
windres assets.rc -O coff -o assets.o || exit /b 1
g++ -std=c++17 -O2 -static -mwindows -finput-charset=UTF-8 desktop.cpp assets.o -lgdiplus -lole32 -lshell32 -lgdi32 -luser32 -o ../Gems.exe
