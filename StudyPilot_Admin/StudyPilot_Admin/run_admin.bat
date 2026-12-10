@echo off
cd /d "%~dp0"
if not exist StudyPilotAdmin.exe call build.bat
echo Admin site : http://localhost:8080/
echo (the USER program must also be running - see README)
StudyPilotAdmin.exe
pause
