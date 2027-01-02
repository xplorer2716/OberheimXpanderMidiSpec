@echo off
rem Builds the viewer with CMake. Usage: build.bat [Release^|Debug]
rem All paths are relative to the folder of this file.
setlocal

set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=Release"

where cmake >nul 2>nul
if errorlevel 1 (
    echo CMake was not found in the PATH.
    exit /b 1
)

pushd "%~dp0"

cmake -S . -B build
if errorlevel 1 goto failed

cmake --build build --config %CONFIG%
if errorlevel 1 goto failed

echo.
echo Program: build\%CONFIG%\XpanderPatchViewer.exe
popd
exit /b 0

:failed
popd
exit /b 1
