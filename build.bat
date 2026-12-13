@echo off
setlocal
cd /D "%~dp0"

if not exist .\build mkdir .\build

rem clang -Wl,/STACK:8388608 -g legacy\main2.cpp -o .\build\legacy.exe -D _CRT_SECURE_NO_WARNINGS=1 -O3

clang -Wl,/STACK:8388608 -g src\main.c -o .\build\main.exe -D _CRT_SECURE_NO_WARNINGS=1 -D ENABLE_ASSERTS=1

