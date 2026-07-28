@echo off
rem Derleme + C API testi. Cikis: 0 yesil, 1 derleme kirik, 2 test kirik.
rem Yol: w64devkit sistem PATH'inde degil, dongunun kendi kabuklari bulamaz.
setlocal
cd /d "%~dp0.."
set "PATH=C:\Users\imrai\tools\w64devkit\bin;%PATH%"
if not exist logs mkdir logs

rem TEK redirect, dosyayi bir kez acar. Onceki surumde her satir logu ayri ayri
rem acip kapatiyordu; Windows'ta bu hizli ac-kapa dongusunde dosya tutamagi
rem serbest kalmadan bir sonraki acilis geliyor ve "dosya baska bir islem
rem tarafindan kullaniliyor" hatasi basiliyordu (derleme yine calisiyordu,
rem sadece o satirin ciktisi kayboluyordu).
(
  echo === make ===
  make
  if errorlevel 1 exit /b 1
  echo === make test ===
  make test
  if errorlevel 1 exit /b 2
) >> logs\selfdev-build.log 2>&1

exit /b 0
