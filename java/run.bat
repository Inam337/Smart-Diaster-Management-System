@echo off
rem Run from the project root (db.properties and database\*.sql are read from the current folder).
cd /d "%~dp0\.."
chcp 65001 >nul
if not exist java\out\sdms\Main.class call java\build.bat
if errorlevel 1 (pause & exit /b 1)
java -Dfile.encoding=UTF-8 -cp "java\out;java\lib\mysql-connector-j.jar" sdms.Main
pause
