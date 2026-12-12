@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
set "CC=gcc"
if not "%~1"=="" set "CC=%~1"
set "FLAGS=-std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude"
set "CORE=members/A/src/loader.c members/A/src/tokenizer.c members/B/src/Index.c members/B/src/persistence.c members/B/src/index_stats.c members/C/src/query_tokenizer.c members/C/src/search.c src/abc_adapter.c src/system.c src/report.c src/benchmark.c src/interface.c src/main.c"
"%CC%" %FLAGS% %CORE% -lm -o build/search.exe
if errorlevel 1 exit /b 1
echo Built build\search.exe
exit /b 0
