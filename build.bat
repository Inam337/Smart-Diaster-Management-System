@echo off
setlocal
cd /d "%~dp0"

rem ---- locate MySQL (headers + libmysql) ----
if "%MYSQL_HOME%"=="" set "MYSQL_HOME=C:\Program Files\MySQL\MySQL Server 8.0"
if not exist "%MYSQL_HOME%\include\mysql.h" (
    echo [ERROR] mysql.h not found in "%MYSQL_HOME%". Set MYSQL_HOME to your MySQL Server folder.
    exit /b 1
)

rem ---- locate g++ (PATH, or the WinLibs package installed by winget) ----
where g++ >nul 2>nul
if errorlevel 1 (
    for /f "delims=" %%i in ('dir /b /s "%LOCALAPPDATA%\Microsoft\WinGet\Packages\g++.exe" 2^>nul') do set "GPP_DIR=%%~dpi"
)
if defined GPP_DIR set "PATH=%GPP_DIR%;%PATH%"
where g++ >nul 2>nul
if errorlevel 1 (
    echo [ERROR] g++ not found. Install MinGW-w64, e.g.:  winget install BrechtSanders.WinLibs.POSIX.UCRT
    exit /b 1
)

if not exist build mkdir build

g++ -std=c++17 -O2 -Wall -Wextra -static-libgcc -static-libstdc++ ^
    -I"%MYSQL_HOME%\include" src\main.cpp -L"%MYSQL_HOME%\lib" -lmysql ^
    -Wl,-Bstatic,--whole-archive -lwinpthread -Wl,--no-whole-archive,-Bdynamic -o build\sdms.exe
if errorlevel 1 (
    echo [ERROR] Compilation FAILED
    exit /b 1
)

rem ---- runtime DLLs next to the exe ----
copy /y "%MYSQL_HOME%\lib\libmysql.dll" build\ >nul
for %%f in (libssl-3-x64.dll libcrypto-3-x64.dll) do (
    if exist "%MYSQL_HOME%\bin\%%f" copy /y "%MYSQL_HOME%\bin\%%f" build\ >nul
    if exist "%MYSQL_HOME%\lib\%%f" copy /y "%MYSQL_HOME%\lib\%%f" build\ >nul
)
echo Build successful: build\sdms.exe
