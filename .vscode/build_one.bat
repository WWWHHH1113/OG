@echo off
rem ==========================================================================
rem  Build one source file into <source dir>\output\<name>.exe
rem
rem    build_one.bat <source>        compile only
rem    build_one.bat <source> run    compile, then launch the window
rem
rem  Toolchain mirrors L0_experiment\...\build.bat: MinGW g++ with the
rem  dynamic freeglut import library (-lfreeglut). The exe therefore needs
rem  freeglut.dll at run time; PATH is set below so it is always found.
rem
rem  Kept pure ASCII on purpose: cmd.exe parses .bat files in the OEM code
rem  page, and UTF-8 Chinese comments get torn apart into bogus commands.
rem ==========================================================================
setlocal

set "PATH=D:\study\mingw64\bin;%PATH%"

set "SRC=%~1"
set "ACTION=%~2"

if "%SRC%"=="" (
    echo [build] usage: build_one.bat ^<source^> [run]
    exit /b 1
)

rem Callers may already have quoted the path, and Code Runner adds ANOTHER
rem layer when the path contains non-ASCII characters, producing ""D:\...\x.C"".
rem %~1 peels only one layer, so peel whatever is left here. for /f with
rem "delims=" keeps the whole string as one token and %%~A drops the quotes;
rem an unquoted path passes through unchanged.
for /f "delims=" %%A in ("%SRC%") do set "SRC=%%~A"

if not exist "%SRC%" (
    echo [build] source not found: %SRC%
    exit /b 1
)

rem %%~dpF = drive+path of the source (with trailing backslash)
rem %%~nF  = file name without extension
for %%F in ("%SRC%") do (
    set "OUTDIR=%%~dpFoutput"
    set "OUTNAME=%%~nF.exe"
)

if not exist "%OUTDIR%" mkdir "%OUTDIR%"

echo [build] g++ "%SRC%" -o "%OUTDIR%\%OUTNAME%"
g++ "%SRC%" -o "%OUTDIR%\%OUTNAME%" -lfreeglut -lopengl32 -lglu32 -Wall -Wextra -g -O0
if errorlevel 1 (
    echo [build] FAILED
    exit /b 1
)
echo [build] OK -^> "%OUTDIR%\%OUTNAME%"

if /i "%ACTION%"=="run" start "" "%OUTDIR%\%OUTNAME%"

endlocal
