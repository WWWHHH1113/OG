@echo off
rem =========================================================================
rem  Course report project - build script (MinGW g++ multi-file build)
rem
rem    build.bat          compile only
rem    build.bat run      compile, then run from this directory
rem
rem  Why not .vscode/build_one.bat:
rem    that helper compiles exactly ONE source file and always links
rem    -lfreeglut.  This project is a multi-file, GL-free software
rem    renderer, so it needs its own build line.
rem
rem  Why every path below is relative:
rem    the project folder has a non-ASCII name.  Passing that absolute path
rem    on a command line makes cmd split it at the first non-ASCII byte.
rem    We cd into the script directory once and then only use relative
rem    paths, so no non-ASCII character ever appears on a command line.
rem
rem  THIS FILE MUST STAY PURE ASCII.
rem    cmd.exe parses .bat files in the OEM code page (GBK on this machine).
rem    A UTF-8 comment with Chinese characters gets decoded wrongly, the
rem    byte offset drifts, and the rest of the file is executed as commands.
rem
rem  Sources are listed explicitly so that adding a module is a visible
rem  change in review, instead of a silent glob.
rem =========================================================================
setlocal

set "PATH=D:\study\mingw64\bin;%PATH%"

rem /d also switches drive if needed; %~dp0 always ends with a backslash
cd /d "%~dp0"

if not exist "output\bin" mkdir "output\bin"

echo [build] compiling ...
g++ -std=c++17 -Wall -Wextra -g -O0 ^
    -Iconfig -Isrc ^
    src\01_render.cpp ^
    src\L02_math.cpp ^
    src\L03_image.cpp ^
    src\L04_path.cpp ^
    src\L05_raster.cpp ^
    src\L06_clip.cpp ^
    src\L07_model.cpp ^
    src\L08_camera.cpp ^
    src\L09_render.cpp ^
    src\L10_texture.cpp ^
    -o output\bin\render.exe

if errorlevel 1 (
    echo [build] FAILED
    exit /b 1
)
echo [build] OK -^> output\bin\render.exe

if /i "%~1"=="run" (
    output\bin\render.exe
)

endlocal
