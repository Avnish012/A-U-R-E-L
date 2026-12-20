$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
$dialog = New-Object System.Windows.Forms.FolderBrowserDialog
$dialog.Description = 'Choisis le dossier qui contient tes films et tes séries'
$dialog.ShowNewFolderButton = $false
if ($dialog.ShowDialog() -ne [System.Windows.Forms.DialogResult]::OK) {
  Write-Host 'Aucun dossier sélectionné.' -ForegroundColor Yellow
  exit 1
}
$bytes = New-Object byte[] 32
$rng = [System.Security.Cryptography.RandomNumberGenerator]::Create()
$rng.GetBytes($bytes)
$token = [Convert]::ToBase64String($bytes).TrimEnd('=').Replace('+','-').Replace('/','_')
$env:MEDIA_LIBRARY_PATH = $dialog.SelectedPath
$env:MEDIA_SERVER_TOKEN = $token
$env:MEDIA_SERVER_PORT = '8096'
Write-Host ''
Write-Host 'Dossier multimédia :' $env:MEDIA_LIBRARY_PATH -ForegroundColor Cyan
Write-Host 'Clé à saisir dans AUREL :' $token -ForegroundColor Yellow
Write-Host 'Recherche des vidéos et démarrage du serveur...' -ForegroundColor Green
node (Join-Path $PSScriptRoot 'server.mjs')
