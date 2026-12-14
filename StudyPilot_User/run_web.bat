@echo off
cd /d "%~dp0"
if not exist StudyPilot.exe call build.bat
echo Student site : http://localhost:8081/
echo Console mode : StudyPilot.exe   (no --web)
StudyPilot.exe --web
pause
