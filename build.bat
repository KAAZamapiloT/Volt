@echo off
setlocal
cd /d "%~dp0"

rem Usage: build.bat [Debug^|Release^|RelWithDebInfo^|MinSizeRel^|all] [clean]
set "REQ=%~1"
if "%REQ%"=="" set "REQ=Release"

set "FOUND="
for %%T in (Debug Release RelWithDebInfo MinSizeRel) do (
    if /i "%REQ%"=="%%T" set "FOUND=%%T"
)

if /i "%REQ%"=="all" goto :all
if not defined FOUND (
    echo Unknown build type: %REQ%
    echo Usage: build.bat [Debug^|Release^|RelWithDebInfo^|MinSizeRel^|all] [clean]
    exit /b 1
)

call :build %FOUND% %2
exit /b %errorlevel%

:all
for %%T in (Debug Release RelWithDebInfo MinSizeRel) do (
    call :build %%T %2 || exit /b 1
)
exit /b 0

:build
set "DIR=build\%1"
echo.
echo === %1 ===
if /i "%2"=="clean" if exist "%DIR%" rmdir /s /q "%DIR%"

cmake -S . -B "%DIR%" -DCMAKE_BUILD_TYPE=%1 || exit /b 1
cmake --build "%DIR%" --config %1 --parallel || exit /b 1
ctest --test-dir "%DIR%" -C %1 --output-on-failure || exit /b 1
exit /b 0
