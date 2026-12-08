@echo off
setlocal
cd /d "%~dp0"
where javac >nul 2>nul
if errorlevel 1 (
    echo [ERROR] javac not found. Install a JDK 11+ and make sure it is on PATH.
    exit /b 1
)
if not exist lib\mysql-connector-j.jar (
    echo [ERROR] lib\mysql-connector-j.jar is missing. Download MySQL Connector/J from https://dev.mysql.com/downloads/connector/j/
    exit /b 1
)
if not exist out mkdir out
javac -encoding UTF-8 -cp lib\mysql-connector-j.jar -d out src\sdms\*.java
if errorlevel 1 (
    echo [ERROR] Compilation FAILED
    exit /b 1
)
echo Build successful: java\out
