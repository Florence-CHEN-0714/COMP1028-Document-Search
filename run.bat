@echo off
setlocal
cd /d "%~dp0"
if not exist build\search.exe (
    echo Missing build\search.exe. Compile with build.bat first.
    pause
    exit /b 1
)
build\search.exe
set "SEARCH_RESULT=%errorlevel%"
pause
exit /b %SEARCH_RESULT%
