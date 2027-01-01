@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0.." || exit /b 1
set "ROOT=%CD%"
set "BUILD=%ROOT%\build-portable"

rem Optional arguments: exact MinGW bin directory, exact CMake bin directory.
rem A standard Qt installation with just one MinGW kit is detected automatically.
set "MINGW_BIN=%~1"
if not defined MINGW_BIN for /f "delims=" %%G in ('where g++.exe 2^>nul') do if not defined MINGW_BIN set "MINGW_BIN=%%~dpG"
if not defined MINGW_BIN for /d %%G in ("%SystemDrive%\Qt\Tools\mingw*") do if exist "%%~fG\bin\g++.exe" call :kit_candidate "%%~fG\bin"
if defined MULTIPLE_KITS goto multiple_kits
if not defined MINGW_BIN goto missing_kit
for %%F in (gcc.exe g++.exe mingw32-make.exe objdump.exe) do if not exist "%MINGW_BIN%\%%F" goto missing_kit

set "CMAKE_EXE="
if not "%~2"=="" set "CMAKE_EXE=%~2\cmake.exe"
if not defined CMAKE_EXE for /f "delims=" %%C in ('where cmake.exe 2^>nul') do if not defined CMAKE_EXE set "CMAKE_EXE=%%C"
if not defined CMAKE_EXE if exist "%SystemDrive%\Qt\Tools\CMake_64\bin\cmake.exe" set "CMAKE_EXE=%SystemDrive%\Qt\Tools\CMake_64\bin\cmake.exe"
if not defined CMAKE_EXE goto missing_cmake
if not exist "%CMAKE_EXE%" goto missing_cmake

rem Use the exact same kit for the compiler, linker and build tool.
set "PATH=%MINGW_BIN%;%PATH%"

echo.
echo === Annihilation Protocol - Windows x64 portable release ===
echo MinGW: "%MINGW_BIN%"
echo CMake: "%CMAKE_EXE%"
echo [1/3] Configure Release...
"%CMAKE_EXE%" -S "%ROOT%" -B "%BUILD%" -G "MinGW Makefiles" ^
    "-DCMAKE_BUILD_TYPE=Release" "-DAP_PORTABLE_RELEASE=ON" ^
    "-DCMAKE_C_COMPILER:FILEPATH=%MINGW_BIN%\gcc.exe" ^
    "-DCMAKE_CXX_COMPILER:FILEPATH=%MINGW_BIN%\g++.exe" ^
    "-DCMAKE_MAKE_PROGRAM:FILEPATH=%MINGW_BIN%\mingw32-make.exe" ^
    "-DCMAKE_OBJDUMP:FILEPATH=%MINGW_BIN%\objdump.exe"
if errorlevel 1 goto failed

echo [2/3] Build executable...
"%CMAKE_EXE%" --build "%BUILD%" --parallel 4
if errorlevel 1 goto failed

echo [3/3] Verify imports and create ZIP...
"%CMAKE_EXE%" -P "%BUILD%\package_portable.cmake"
if errorlevel 1 goto failed

echo.
echo SUCCESS. Your playable Windows release is in:
echo "%ROOT%\dist"
echo Extract the complete ZIP before playing.
popd
exit /b 0

:kit_candidate
if defined MINGW_BIN set "MULTIPLE_KITS=1"
set "MINGW_BIN=%~1"
exit /b 0

:multiple_kits
echo ERROR: Multiple Qt MinGW kits were found. Specify the desired x64 kit explicitly.
goto usage

:missing_kit
echo ERROR: A complete Windows x64 MinGW kit was not found.
echo It must contain gcc.exe, g++.exe, mingw32-make.exe and objdump.exe.
goto usage

:missing_cmake
echo ERROR: CMake was not found. Use your Qt Creator CMake bin directory.
goto usage

:usage
echo Usage:
echo packaging\build_release.cmd "C:\Qt\Tools\mingw1310_64\bin" "C:\Qt\Tools\CMake_64\bin"
echo Adjust the example paths to your installed tools.
goto failed

:failed
echo.
echo FAILED. No new release was produced by a failed build or import check.
echo If you changed compiler kits, remove only build-portable and run again.
popd
exit /b 1

