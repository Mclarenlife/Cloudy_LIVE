@echo off
setlocal
cd /d "%~dp0"
where node >nul 2>nul
if errorlevel 1 (
  for /f "usebackq delims=" %%N in (`powershell.exe -NoProfile -Command "(Get-AppxPackage -Name OpenAI.CodexPrimaryRuntime).InstallLocation"`) do set "PATH=%%N\dependencies\node\bin;%PATH%"
)
where node >nul 2>nul
if errorlevel 1 (
  if exist "dist\Cloudy-LIVE.html" (
    start "" "dist\Cloudy-LIVE.html"
    exit /b
  )
  echo Install Node.js 22.12+ and pnpm, then try again.
  pause
  exit /b 1
)
if not exist "node_modules\ws" (
  call pnpm install --frozen-lockfile || goto fail
)
if not exist "dist\index.html" (
  call pnpm run build || goto fail
)
set PORT=4177
node server.js --open
:fail
pause
