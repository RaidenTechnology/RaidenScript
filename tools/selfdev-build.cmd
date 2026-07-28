@echo off
rem Derleme + C API testi. Cikis: 0 yesil, 1 derleme kirik, 2 test kirik.
rem Yol: w64devkit sistem PATH'inde degil, dongunun kendi kabuklari bulamaz.
rem NOT: bu dosya SADECE ASCII olmali - cmd.exe non-ASCII baytlarda satir
rem yapisini kaybediyor ve 'rem' satirlarini komut sanip calistirmaya kalkiyor.
setlocal
cd /d "%~dp0.."
set "PATH=C:\Users\imrai\tools\w64devkit\bin;%PATH%"
if not exist logs mkdir logs

rem TARIHCE - iki hatanin ortasindaki dogru bicim burasi:
rem   1) Her satirin ciktisini ayri ayri yonlendirmek (ilk surum) Windows'ta
rem      "dosya baska bir islem tarafindan kullaniliyor" gurultusu basiyordu:
rem      hizli ac-kapa dongusunde tutamak serbest kalmadan bir sonraki acilis
rem      geliyor.
rem   2) Her seyi TEK bir "( ... ) >> log" blogunun icine almak (ikinci surum)
rem      daha kotusuydu: blok yonlendirmeliyken icerideki 'exit /b 1' betigi
rem      bitirmiyor, akis sondaki 'exit /b 0'a dusuyordu, yani KIRIK DERLEME
rem      YESIL bildiriliyordu ve dongu kirmizida commit edebiliyordu.
rem Cozum: her adim kendi blogunda yonlendirilir, cikis kodu blogun DISINDA
rem okunur. Boylece hem tutamak yarisi yok, hem exit kodu gercek.

( echo === make === & make ) >> logs\selfdev-build.log 2>&1
if errorlevel 1 exit /b 1

( echo === make test === & make test ) >> logs\selfdev-build.log 2>&1
if errorlevel 1 exit /b 2

exit /b 0
