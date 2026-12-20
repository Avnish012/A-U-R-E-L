@echo off
title AUREL Media Server
cd /d "%~dp0"
where node >nul 2>nul
if errorlevel 1 (
  echo Node.js 20 ou plus recent est necessaire.
  echo Installe Node.js depuis https://nodejs.org/
  pause
  exit /b 1
)
echo.
echo Demarrage de AUREL Media...
echo Ouvre ensuite http://localhost:8096
echo Pour arreter le serveur, ferme cette fenetre.
echo.
node server\server.mjs
pause
