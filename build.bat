@echo off
setlocal
cd /D "%~dp0"

if not exist .\build mkdir .\build

clang -Wl,/STACK:8388608 -g src\main.c -o .\build\main.exe -D _CRT_SECURE_NO_WARNINGS=1 -D ENABLE_ASSERTS=1 -O3

