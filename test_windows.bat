@echo off
setlocal
cd /d "%~dp0"
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude src/Domain.cpp src/DispatchCenter.cpp src/Persistence.cpp src/Performance.cpp tests/test_main.cpp -o tests_runner.exe
if errorlevel 1 exit /b 1
tests_runner.exe
pause
