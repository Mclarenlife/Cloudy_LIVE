@echo off
setlocal
cd /d "%~dp0"
if not exist "local-player\Cloudy-Live.exe" (
  echo Build the optional Cloudy client first. See README.md.
  pause
  exit /b 1
)
set CLOUDY_RESOURCES=%~dp0local-player\resources
set CLOUDY_LIVE=1
start "" "%~dp0local-player\Cloudy-Live.exe"
