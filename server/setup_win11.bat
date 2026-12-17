@echo off
setlocal
set "ROOT=%~dp0.."
set "GAMES=C:\Games"
set "SERVER=%ROOT%\build\server\Release\litecloud-server.exe"
if not exist "%SERVER%" set "SERVER=%ROOT%\litecloud-server.exe"
set "CLIENT=%ROOT%\client"

if not exist "%SERVER%" (
  echo litecloud-server.exe not found. Build it on Windows or extract the Windows release bundle beside client\.
  exit /b 1
)
if not exist "%CLIENT%\index.html" (
  echo Client files not found at "%CLIENT%".
  exit /b 1
)
if not defined LITECLOUD_TOKEN (
  echo Set LITECLOUD_TOKEN to a random secret of at least 32 characters before running this script.
  exit /b 1
)
if not exist "%GAMES%" mkdir "%GAMES%"
if not exist "%GAMES%" (
  echo Could not create "%GAMES%". Check Windows folder permissions.
  exit /b 1
)

echo Scanning trusted executables under %GAMES% when the authenticated catalog is requested.
echo Configure your authenticated HTTPS tunnel to forward to http://127.0.0.1:8080.
echo No inbound Windows Firewall rules are needed for an outbound tunnel; do not expose this HTTP listener directly.
echo.
"%SERVER%" --games-root "%GAMES%" --client-root "%CLIENT%" --port 8080
endlocal
