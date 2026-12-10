@echo off
rem Builds symscan against the known-good LLVM/Clang development install.

set ENV_ROOT=D:\repos\Rikitav\Capiparity\capiparity-env\Library
set VCVARS=C:\Program Files\Microsoft Visual Studio\18\Professional\VC\Auxiliary\Build\vcvars64.bat

if not exist "%ENV_ROOT%\bin\cmake.exe" (
	echo SYMSCAN_ENV_MISSING: %ENV_ROOT%
	exit /b 1
)

call "%VCVARS%"
if errorlevel 1 ( echo VCVARS_FAILED & exit /b 1 )

"%ENV_ROOT%\bin\cmake.exe" -B build -G Ninja ^
	-DCMAKE_MAKE_PROGRAM="%ENV_ROOT%\bin\ninja.exe" ^
	-DCMAKE_PREFIX_PATH="%ENV_ROOT%" ^
	-DCMAKE_BUILD_TYPE=Release
if errorlevel 1 ( echo CONFIGURE_FAILED & exit /b 1 )

"%ENV_ROOT%\bin\cmake.exe" --build build
if errorlevel 1 ( echo BUILD_FAILED & exit /b 1 )

echo BUILD_OK
