@echo off
rem Double-click after reinstalling Windows to put BEAST's setup back.
rem Runs beast-rebuild.ps1 -Restore: reinstalls apps, HASS.Agent and Vibepollo, restores their settings
rem (commands, sensors, game apps, paired TVs), the Automations scripts and tasks, and Wake-on-LAN.
rem It uses the newest backup on E:, or if E: is empty, the newest zip on Home Assistant
rem (\\192.168.1.133\share\beast-backup - it asks for the Samba login, user dave).
rem The script is copied to a local temp folder first, because Windows won't run it elevated from a network share.
set "SRC=%~dp0beast-rebuild.ps1"
set "TMPS=%TEMP%\beast-rebuild.ps1"
copy /Y "%SRC%" "%TMPS%" >nul || (echo Couldn't copy beast-rebuild.ps1 from %~dp0 & pause & exit /b 1)
powershell -NoProfile -ExecutionPolicy Bypass -File "%TMPS%" -Restore
