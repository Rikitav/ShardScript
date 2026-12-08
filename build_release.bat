@echo off
rem =====================================================================
rem  CMake + Visual Studio Dynamic Environment Build Script (Release)
rem =====================================================================
setlocal
cd /d "%~dp0"

set PRESET=windows-x64-release
set BUILD_DIR=out/build/windows/x64-release
set CONFIG=Release

echo [1/4] Searching for Visual Studio installations...

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo Error: vswhere.exe not found. Visual Studio might not be installed.
    pause
    exit /b 1
)

set "VS_PATH="
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
    set "VS_PATH=%%i"
)

if "%VS_PATH%"=="" (
    echo Error: Could not find any Visual Studio installations with C++ tools.
    pause
    exit /b 1
)

echo Found installation at: "%VS_PATH%"

rem =====================================================================
rem [2/4] Loading vcvars environment variables
rem =====================================================================
echo [2/4] Loading x64 Native Developer Tools environment...

set "VCVARS_BAT=%VS_PATH%\VC\Auxiliary\Build\vcvarsall.bat"
if not exist "%VCVARS_BAT%" (
    echo Error: vcvarsall.bat not found at "%VCVARS_BAT%"
    pause
    exit /b 1
)

call "%VCVARS_BAT%" x64
if %errorlevel% neq 0 (
    echo Error: Failed to load vcvars environment.
    pause
    exit /b %errorlevel%
)

rem =====================================================================
rem [3/4] Configuring the CMake Project
rem =====================================================================
echo [3/4] Configuring CMake (%PRESET%)...
cmake --preset %PRESET%
if %errorlevel% neq 0 (
    echo Warning: Ninja preset configuration failed. Falling back to Visual Studio generator...
    cmake -S . -B %BUILD_DIR%
)

if %errorlevel% neq 0 (
    echo Error: CMake configuration failed.
    pause
    exit /b %errorlevel%
)

rem =====================================================================
rem [4/4] Compiling the Project
rem =====================================================================
echo [4/4] Building the project (%CONFIG% configuration)...
cmake --build %BUILD_DIR% --config %CONFIG%
if %errorlevel% neq 0 (
    echo Error: Build process failed.
    pause
    exit /b %errorlevel%
)

echo Success: Build completed successfully!
pause
