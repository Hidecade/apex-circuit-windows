@echo off
setlocal
cd /d "%~dp0"
if not exist dist mkdir dist
x86_64-w64-mingw32-clang++ -std=c++20 -DAPEX_INDEPENDENT=1 -DUNICODE -D_UNICODE -Wno-unknown-pragmas -ferror-limit=0 -O1 -static -municode -mwindows desktop/windows/ApexCircuit.cpp -o dist/APEX140.exe -lole32 -lwindowscodecs -lopengl32 -lglu32 -lwinmm -ldinput8 -ldxguid -lxinput9_1_0 -lshell32 -lgdi32 -luser32 -Wl,--stack,16777216
exit /b %errorlevel%
