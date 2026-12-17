@echo off
rem FastFoodSys: Windows build. Uses MSVC if cl is on PATH, otherwise mingw32-make.
rem   build.bat          build bin\FFS.EXE
rem   build.bat test     build and run the unit tests
rem   build.bat clean    remove bin\ and obj\
setlocal EnableDelayedExpansion
cd /d "%~dp0"

if "%~1"=="" goto args_ok
if /i "%~1"=="test" goto args_ok
if /i "%~1"=="clean" goto clean
echo Usage: build.bat [test ^| clean]
exit /b 2

:args_ok
where cl >nul 2>nul
if not errorlevel 1 goto msvc
where mingw32-make >nul 2>nul
if not errorlevel 1 goto mingw
echo ERROR: neither cl nor mingw32-make is on PATH. See README.md, Prerequisites.
exit /b 1

:mingw
if /i "%~1"=="test" (mingw32-make test) else (mingw32-make)
exit /b %errorlevel%

:msvc
set "CL_FLAGS=/nologo /W4 /WX /std:c11 /O2 /D_CRT_SECURE_NO_WARNINGS /Isrc"
rem Same source selection as the Makefile: no POSIX files, no optional ODBC backend.
set "SRCS="
for /d %%D in (src\*) do for %%F in (%%D\*.c) do (
    set "NAME=%%~nF"
    set "SKIP="
    if /i "!NAME:~-5!"=="_ansi" set "SKIP=1"
    if /i "!NAME:~-6!"=="_posix" set "SKIP=1"
    if /i "!NAME!"=="store_odbc" set "SKIP=1"
    if not defined SKIP set "SRCS=!SRCS! %%F"
)
if not exist bin mkdir bin
if not exist obj\msvc mkdir obj\msvc
if /i "%~1"=="test" goto msvc_test
cl %CL_FLAGS% /Foobj\msvc\ /Fe:bin\FFS.EXE src\main.c !SRCS!
exit /b %errorlevel%

:msvc_test
if not exist tests\*.c (
    echo No tests yet.
    exit /b 0
)
cl %CL_FLAGS% /Foobj\msvc\ /Fe:bin\ffs_tests.exe tests\*.c !SRCS!
if errorlevel 1 exit /b 1
bin\ffs_tests.exe
exit /b %errorlevel%

:clean
if exist bin rmdir /s /q bin
if exist obj rmdir /s /q obj
exit /b 0
