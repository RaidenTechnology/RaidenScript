@echo off
rem Tek gelistirme turu: duran brief'i Claude'a verir, ciktiyi loga yazar.
rem %1 = model kimligi (ornek: claude-sonnet-5)
rem Prompt bir DOSYADAN okunur; cmd'nin tirnak/satir sonu kurallariyla bogusmamak
rem icin cagriyi PowerShell yapiyor (review-jam.ps1'de calistigi dogrulanan yol).
setlocal
cd /d "%~dp0.."
set "PATH=C:\Users\imrai\tools\w64devkit\bin;%PATH%"
if not exist logs mkdir logs

rem --effort max: karar kalitesi yuksek olsun; token tasarrufu dusunme tarafinda
rem degil, brief'teki "TOKEN DISCIPLINE" kurallariyla is tarafinda yapiliyor.
powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "$p = Get-Content -Raw 'tools\selfdev-prompt.txt'; claude -p $p --model '%~1' --effort max --permission-mode bypassPermissions --max-turns 120" ^
  >> logs\selfdev-claude.log 2>&1

exit /b %errorlevel%
