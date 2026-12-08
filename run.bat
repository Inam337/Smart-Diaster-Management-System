@echo off
cd /d "%~dp0"
chcp 65001 >nul
if not exist build\sdms.exe call build.bat
if errorlevel 1 (pause & exit /b 1)
build\sdms.exe
pause
