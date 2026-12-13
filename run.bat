@chcp 65001 > nul
@echo off
setlocal
cd /D "%~dp0"

pushd .\build
.\main.exe
popd


