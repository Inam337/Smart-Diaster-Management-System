@echo off
setlocal enabledelayedexpansion
cd /d "%~dp0"

net session >nul 2>&1
if errorlevel 1 (
    echo This must run as Administrator.
    echo Right-click reset_mysql.bat and choose "Run as administrator".
    pause
    exit /b 1
)

set "BIN=C:\Program Files\MySQL\MySQL Server 8.0\bin"
set "INI=C:\ProgramData\MySQL\MySQL Server 8.0\my.ini"

echo Resetting MySQL root password to admin123 ...
echo [1] stopping MySQL80 > reset.log
net stop MySQL80 >> reset.log 2>&1

> reset.sql echo ALTER USER 'root'@'localhost' IDENTIFIED BY 'admin123';

echo [2] starting mysqld with init-file >> reset.log
start "" /b "%BIN%\mysqld.exe" --defaults-file="%INI%" --init-file="%CD%\reset.sql"

set "APPLIED=no"
for /l %%i in (1,1,30) do (
    if "!APPLIED!"=="no" (
        timeout /t 2 /nobreak >nul
        "%BIN%\mysqladmin.exe" -uroot -padmin123 ping >nul 2>&1 && set "APPLIED=yes"
    )
)
echo [3] password applied: !APPLIED! >> reset.log

"%BIN%\mysqladmin.exe" -uroot -padmin123 shutdown >nul 2>&1
timeout /t 5 /nobreak >nul
taskkill /f /im mysqld.exe >nul 2>&1

echo [4] starting MySQL80 service >> reset.log
net start MySQL80 >> reset.log 2>&1
del reset.sql >nul 2>&1

type reset.log
echo.
echo Done. Tell Claude to run the demo.
pause
