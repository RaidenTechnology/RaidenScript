@echo off
rem Derleme + C API testi. Cikis: 0 yesil, 1 derleme kirik, 2 test kirik.
rem Yol: w64devkit sistem PATH'inde degil, dongunun kendi kabuklari bulamaz.
setlocal
cd /d "%~dp0.."
set "PATH=C:\Users\imrai\tools\w64devkit\bin;%PATH%"
if not exist logs mkdir logs

echo === make === >> logs\selfdev-build.log
make >> logs\selfdev-build.log 2>&1
if errorlevel 1 exit /b 1

echo === make test === >> logs\selfdev-build.log
make test >> logs\selfdev-build.log 2>&1
if errorlevel 1 exit /b 2

exit /b 0
