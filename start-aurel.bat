@echo off
setlocal EnableExtensions
cd /d "%~dp0"
title AUREL Media - Centre de controle
set "AUREL_URL=http://127.0.0.1:8096"
set "AUREL_DATA_DIR=%LOCALAPPDATA%\AUREL Media\data"
if not defined LOCALAPPDATA set "AUREL_DATA_DIR=%USERPROFILE%\.aurel-media\data"
set "PID_FILE=%AUREL_DATA_DIR%\server.pid"
if not defined AUREL_BACKUP_DIR set "AUREL_BACKUP_DIR=%USERPROFILE%\Documents\AUREL Media Backups"

:MENU
cls
echo.
echo  ==============================================
echo             A U R E L   M E D I A
echo                CENTRE DE CONTROLE
echo  ==============================================
echo.
echo    1. Demarrer le serveur AUREL
echo    2. Installer / configurer AUREL ID
echo    3. Verifier l'etat du serveur
echo    4. Ouvrir AUREL sur ce PC
echo    5. Sauvegarder les donnees maintenant
echo    6. Arreter le serveur
echo    7. Quitter
echo.
choice /c 1234567 /n /m "Choisis une option : "
if errorlevel 7 goto END
if errorlevel 6 goto STOP_SERVER
if errorlevel 5 goto BACKUP_DATA
if errorlevel 4 goto OPEN_LOCAL
if errorlevel 3 goto STATUS
if errorlevel 2 goto SETUP_ID
if errorlevel 1 call :START_SERVER
goto MENU

:CHECK_NODE
where node >nul 2>nul
if errorlevel 1 (
  echo.
  echo Node.js 20 ou plus recent est necessaire.
  echo Installe-le depuis https://nodejs.org/
  echo Puis relance ce fichier.
  pause
  exit /b 1
)
for /f "tokens=1 delims=." %%V in ('node -p "process.versions.node"') do set "NODE_MAJOR=%%V"
if %NODE_MAJOR% LSS 20 (
  echo.
  echo Version Node.js detectee : 
  node --version
  echo AUREL necessite Node.js 20 ou plus recent.
  pause
  exit /b 1
)
exit /b 0

:IS_RUNNING
powershell -NoProfile -Command "try { Invoke-RestMethod -Uri '%AUREL_URL%/api/health' -TimeoutSec 2 | Out-Null; exit 0 } catch { exit 1 }" >nul 2>nul
exit /b %errorlevel%

:START_SERVER
call :CHECK_NODE
if errorlevel 1 exit /b 1
call :IS_RUNNING
if not errorlevel 1 (
  echo.
  echo AUREL est deja demarre.
  pause
  exit /b 0
)
if not exist "%AUREL_DATA_DIR%" mkdir "%AUREL_DATA_DIR%"
echo.
echo Creation de la sauvegarde automatique avant demarrage...
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0backup-aurel-data.ps1" -DataDir "%AUREL_DATA_DIR%" -BackupDir "%AUREL_BACKUP_DIR%"
if errorlevel 1 (
  echo Le serveur ne demarrera pas si la sauvegarde echoue.
  pause
  exit /b 1
)
echo.
echo Verification de la syntaxe du serveur...
node --check server/server.mjs
if errorlevel 1 (
  echo Le fichier serveur contient une erreur de syntaxe. Consulte le message ci-dessus.
  pause
  exit /b 1
)
if not exist "%AUREL_DATA_DIR%" mkdir "%AUREL_DATA_DIR%"
echo Demarrage de AUREL Media...
powershell -NoProfile -ExecutionPolicy Bypass -Command "$out=Join-Path $env:AUREL_DATA_DIR 'server.log'; $err=Join-Path $env:AUREL_DATA_DIR 'server-error.log'; $p=Start-Process -FilePath 'node' -ArgumentList @('server/server.mjs') -WorkingDirectory '%~dp0' -RedirectStandardOutput $out -RedirectStandardError $err -WindowStyle Hidden -PassThru; Set-Content -LiteralPath '%PID_FILE%' -Value $p.Id -Encoding ascii; Write-Host ('PID serveur : '+$p.Id)"
if errorlevel 1 (
  echo Impossible de lancer le processus Node.js.
  pause
  exit /b 1
)
for /l %%I in (1,1,30) do (
  timeout /t 1 /nobreak >nul
  call :IS_RUNNING
  if not errorlevel 1 goto SERVER_READY
)
echo.
echo AUREL ne repond pas apres 30 secondes. Dernieres erreurs :
powershell -NoProfile -Command "$f=Join-Path $env:AUREL_DATA_DIR 'server-error.log'; if(Test-Path $f){Get-Content $f -Tail 35}; $o=Join-Path $env:AUREL_DATA_DIR 'server.log'; if(Test-Path $o){Write-Host '--- Journal serveur ---';Get-Content $o -Tail 20}"
echo.
echo Les journaux sont dans : %AUREL_DATA_DIR%
pause
exit /b 1

:SERVER_READY
echo.
echo AUREL Media est demarre.
echo Adresse locale : %AUREL_URL%
echo La console du serveur est reduite dans la barre des taches.
pause
exit /b 0

:SETUP_ID
call :CHECK_NODE
if errorlevel 1 goto MENU
call :IS_RUNNING
if errorlevel 1 (
  echo.
  echo Le serveur doit etre demarre. Demarrage automatique...
  call :START_SERVER
  if errorlevel 1 goto MENU
)
echo.
echo Configuration du compte prive AUREL ID
powershell -NoProfile -ExecutionPolicy Bypass -Command "$ErrorActionPreference='Stop'; $server='%AUREL_URL%'; try { $state=Invoke-RestMethod -Uri ($server+'/api/auth/status') -TimeoutSec 5 } catch { Write-Host 'Le serveur AUREL ne repond pas.' -ForegroundColor Red; exit 1 }; if($state.configured){ Write-Host 'AUREL ID est deja configure. Aucun nouveau compte ne sera cree.' -ForegroundColor Yellow; exit 0 }; $username=Read-Host 'Choisis ton identifiant'; $secure=Read-Host 'Choisis un mot de passe (12 caracteres minimum)' -AsSecureString; $ptr=[Runtime.InteropServices.Marshal]::SecureStringToBSTR($secure); try { $password=[Runtime.InteropServices.Marshal]::PtrToStringBSTR($ptr); $body=@{username=$username;password=$password}|ConvertTo-Json; $result=Invoke-RestMethod -Method Post -Uri ($server+'/api/auth/setup') -ContentType 'application/json' -Body $body -TimeoutSec 15; Write-Host ('Compte AUREL ID cree : '+$result.account.username) -ForegroundColor Green; Write-Host 'Le compte reste stocke sur ce PC.' } catch { Write-Host ('Configuration impossible : '+$_.Exception.Message) -ForegroundColor Red; exit 1 } finally { if($ptr -ne [IntPtr]::Zero){[Runtime.InteropServices.Marshal]::ZeroFreeBSTR($ptr)}; $password=$null; $body=$null }"
echo.
pause
goto MENU

:BACKUP_DATA
echo.
call :IS_RUNNING
if not errorlevel 1 (
  echo Arrete le serveur avant une sauvegarde manuelle pour eviter une copie incoherente.
  echo Utilise d'abord l'option 6, puis relance cette sauvegarde.
  pause
  goto MENU
)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0backup-aurel-data.ps1" -DataDir "%AUREL_DATA_DIR%" -BackupDir "%AUREL_BACKUP_DIR%"
echo.
pause
goto MENU

:STATUS
echo.
call :IS_RUNNING
if errorlevel 1 (
  echo AUREL Media est arrete.
) else (
  echo AUREL Media fonctionne sur %AUREL_URL%.
  powershell -NoProfile -Command "try{$s=Invoke-RestMethod -Uri '%AUREL_URL%/api/auth/status' -TimeoutSec 3; if($s.configured){Write-Host 'AUREL ID : configure'}else{Write-Host 'AUREL ID : premier compte a creer'}}catch{}"
)
pause
goto MENU

:OPEN_LOCAL
call :IS_RUNNING
if errorlevel 1 (
  echo.
  echo Le serveur est arrete. Demarrage...
  call :START_SERVER
  call :IS_RUNNING
  if errorlevel 1 goto MENU
)
start "" "%AUREL_URL%"
goto MENU

:STOP_SERVER
echo.
powershell -NoProfile -ExecutionPolicy Bypass -Command "$f='%PID_FILE%'; if(Test-Path -LiteralPath $f){ try{$id=[int](Get-Content -LiteralPath $f -Raw); $p=Get-CimInstance Win32_Process -Filter ('ProcessId='+$id); if($p -and $p.CommandLine -match 'server[\\/]server\.mjs'){Stop-Process -Id $id -Force; Write-Host 'Serveur AUREL arrete.'}else{Write-Host 'Aucun processus AUREL correspondant trouve.'}; Remove-Item -LiteralPath $f -Force}catch{Write-Host ('Arret impossible : '+$_.Exception.Message) -ForegroundColor Red} }else{Write-Host 'Aucun identifiant de processus enregistre. Le serveur est peut-etre deja arrete.'}"
pause
goto MENU

:END
exit /b 0
