@echo off
setlocal
cd /d "%~dp0"
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude src/Domain.cpp src/DispatchCenter.cpp src/Persistence.cpp src/Performance.cpp src/Application.cpp src/main.cpp -o dispatch.exe
if errorlevel 1 (
 echo Build failed. Install a recent MinGW-w64 GCC with C++17 support and add its bin folder to PATH.
 pause
 exit /b 1
)
echo Build successful. Run dispatch.exe from this folder.
pause
