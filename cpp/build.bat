@echo off
rem Builds build\Viz2.0\Viz2.0.exe. Needs MinGW-w64 (g++), CMake, Ninja and git on PATH.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0fetch-deps.ps1" || exit /b 1
cmake -S "%~dp0." -B "%~dp0build" -G Ninja -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build "%~dp0build" || exit /b 1
