@echo off
rem Double-click to back up BEAST's setup now (E: plus a zip on Home Assistant).
set "SRC=%~dp0beast-rebuild.ps1"
set "TMPS=%TEMP%\beast-rebuild.ps1"
copy /Y "%SRC%" "%TMPS%" >nul || (echo Couldn't copy beast-rebuild.ps1 from %~dp0 & pause & exit /b 1)
powershell -NoProfile -ExecutionPolicy Bypass -File "%TMPS%" -Backup
