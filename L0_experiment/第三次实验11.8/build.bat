@echo off
rem Build / run helper for the CG experiment sources (MinGW g++ + freeglut).
rem
rem   build.bat                 compile and run L08.C
rem   build.bat build L08.C     compile only
rem   build.bat run   L08.C     compile, then launch the window
rem
rem On Windows _WIN32 is defined, so the program takes the glutMainLoop()
rem branch and the OpenCV pixel-compare block is not compiled in.
setlocal

set ACTION=%~1
set SRC=%~2

if "%ACTION%"=="" set ACTION=run
if "%SRC%"==""    set SRC=L08.C

if not exist "%SRC%" (
    echo [build] source not found: %SRC%
    exit /b 1
)

rem All binaries go to <source dir>\output\ so every experiment folder keeps
rem its sources clean and the produced .exe never litters the source tree.
for %%F in ("%SRC%") do set "OUTDIR=%%~dpFoutput"
for %%F in ("%SRC%") do set "OUTNAME=%%~nF.exe"
if not exist "%OUTDIR%" mkdir "%OUTDIR%"
set "OUT=%OUTDIR%\%OUTNAME%"

echo [build] g++ "%SRC%" -o "%OUT%"
g++ "%SRC%" -o "%OUT%" -lfreeglut -lopengl32 -lglu32 -Wall -Wextra
if errorlevel 1 (
    echo [build] FAILED
    exit /b 1
)
echo [build] OK -^> "%OUT%"

if /i "%ACTION%"=="run" start "" "%OUT%"

endlocal
