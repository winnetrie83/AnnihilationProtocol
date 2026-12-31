@echo off
setlocal EnableDelayedExpansion
cd /d "%~dp0.."
set "INCLUDES="
for /d /r src %%D in (*) do set INCLUDES=!INCLUDES! -I"%%D"
set "SOURCES="
for %%F in (src\world\*.cpp src\tanks\*.cpp) do set SOURCES=!SOURCES! "%%F"
set "EXE=%TEMP%\ap_headless_%RANDOM%.exe"
g++ -std=c++17 -O1 -Wall -Wextra -pthread !INCLUDES! tests\headless_regression.cpp src\map\map_data.cpp src\map\prefab.cpp src\map\map_file.cpp !SOURCES! src\network\tcp.cpp src\network\lan.cpp -lws2_32 -liphlpapi -o "%EXE%"
if errorlevel 1 exit /b 1
"%EXE%"
set "RESULT=%ERRORLEVEL%"
del "%EXE%"
exit /b %RESULT%
