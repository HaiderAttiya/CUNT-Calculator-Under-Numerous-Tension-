@echo off
setlocal EnableDelayedExpansion
cd /d "%~dp0"

set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=Release"
set "CLEAN=%~2"

rem --- Detect Visual Studio via vswhere -------------------------------
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo ERROR: vswhere.exe not found at "%VSWHERE%"
    exit /b 1
)
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_INSTALL=%%I"
if not defined VS_INSTALL (
    echo ERROR: No Visual Studio with x64 C++ tools found
    exit /b 1
)
echo Using Visual Studio: %VS_INSTALL%

rem --- Initialize x64 compiler environment ---------------------------
call "%VS_INSTALL%\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul
if errorlevel 1 (
    echo ERROR: vcvarsall.bat failed
    exit /b 1
)

set "CMAKE_EXE="
where cmake >nul 2>nul && set "CMAKE_EXE=cmake"
if not defined CMAKE_EXE (
    if exist "%ProgramFiles%\CMake\bin\cmake.exe" set "CMAKE_EXE=%ProgramFiles%\CMake\bin\cmake.exe"
)
if not defined CMAKE_EXE (
    echo ERROR: cmake not found on PATH or in %ProgramFiles%\CMake\bin
    exit /b 1
)
echo Using CMake: %CMAKE_EXE%

rem --- Clean build tree when requested ------------------------------
if /i "%CLEAN%"=="clean" (
    echo Cleaning build directory...
    if exist build rmdir /s /q build
)

rem --- Configure -----------------------------------------------------
if not exist build mkdir build
pushd build
"%CMAKE_EXE%" .. -G "Visual Studio 18 2026" -A x64 -DCMAKE_BUILD_TYPE=%CONFIG% -DCMAKE_CONFIGURATION_TYPES=%CONFIG%
if errorlevel 1 (
    popd
    echo ERROR: CMake configure failed
    exit /b 1
)

rem --- Build ----------------------------------------------------------
"%CMAKE_EXE%" --build . --config %CONFIG%
set "BUILD_RC=%ERRORLEVEL%"
popd
if not "%BUILD_RC%"=="0" (
    echo ERROR: Build failed
    exit /b %BUILD_RC%
)

rem --- Run tests ------------------------------------------------------
pushd build
ctest -C %CONFIG% --output-on-failure
set "TEST_RC=%ERRORLEVEL%"
popd
if not "%TEST_RC%"=="0" (
    echo ERROR: Tests failed
    exit /b %TEST_RC%
)

echo.
echo Build succeeded. Executable: %CD%\build\%CONFIG%\Calculator.exe
exit /b 0
