@echo off
cd /d "%~dp0"
echo Building StudyPilot ADMIN...
g++ -std=c++11 -O2 -o StudyPilotAdmin.exe *.cpp -lws2_32
if errorlevel 1 (
  echo.
  echo BUILD FAILED
  pause
  exit /b 1
)
echo Build OK. Run run_admin.bat
pause
