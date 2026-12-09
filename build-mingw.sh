#!/bin/sh
# Cross-compile from Linux with MinGW-w64 (apt install mingw-w64).
set -e
mkdir -p build
x86_64-w64-mingw32-windres -I res res/app.rc -O coff -o build/app.res.o
x86_64-w64-mingw32-g++ -std=c++17 -O2 -Wall -Wextra -municode -mwindows -static -s \
  -DUNICODE -D_UNICODE src/main.cpp build/app.res.o -o build/FullHalfCapsNumL.exe \
  -luser32 -lgdi32 -lshell32 -ladvapi32 -limm32
echo "Built build/FullHalfCapsNumL.exe"
