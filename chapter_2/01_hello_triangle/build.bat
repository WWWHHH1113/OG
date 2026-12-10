@echo off
setlocal
rem ------------------------------------------------------------
rem  Build 01_hello_triangle with MinGW-w64 gcc + freeglut (static)
rem  Usage:
rem    build        compile only
rem    build run    compile and run
rem  third_party lives at the project root (..\..), referenced
rem  relatively so the broken system freeglut is not used.
rem ------------------------------------------------------------
set "NAME=01_hello_triangle"
set "ROOT=%~dp0..\.."

rem Close a previously running instance: Windows locks the .exe and
rem ld would fail with "cannot open output file ... Permission denied".
taskkill /IM "%NAME%.exe" /F >nul 2>&1

rem All binaries go to <this dir>\output\ (keeps the source dir clean).
set "OUTDIR=%~dp0output"
if not exist "%OUTDIR%" mkdir "%OUTDIR%"

gcc "%~dp0%NAME%.c" -o "%OUTDIR%\%NAME%.exe" -DFREEGLUT_STATIC -I"%ROOT%\third_party\freeglut\include" "%ROOT%\third_party\freeglut\lib\libfreeglut.a" -lopengl32 -lglu32 -lgdi32 -lwinmm -luser32 -std=c17 -Wall -Wextra -g -O0

if errorlevel 1 (
    echo.
    echo [FAIL] build error, see the messages above
    exit /b 1
)

echo [OK] %OUTDIR%\%NAME%.exe
if /i "%~1"=="run" start "" "%OUTDIR%\%NAME%.exe"
endlocal
