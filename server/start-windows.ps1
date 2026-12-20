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
$rng.Dispose()
$token = [Convert]::ToBase64String($bytes).TrimEnd('=').Replace('+','-').Replace('/','_')
$env:MEDIA_LIBRARY_PATH = $dialog.SelectedPath
$env:MEDIA_SERVER_TOKEN = $token
$env:MEDIA_SERVER_PORT = '8096'
$bundledNode = Join-Path $PSScriptRoot 'runtime\node.exe'
if (Test-Path $bundledNode) {
  $node = $bundledNode
} else {
  $nodeCommand = Get-Command node -ErrorAction SilentlyContinue
  if (-not $nodeCommand) {
    [System.Windows.Forms.MessageBox]::Show('Node.js est introuvable. Réinstalle AUREL Media ou installe Node.js 20+.','AUREL Media') | Out-Null
    exit 1
  }
  $node = $nodeCommand.Source
}
Write-Host ''
Write-Host 'Dossier multimédia :' $env:MEDIA_LIBRARY_PATH -ForegroundColor Cyan
Write-Host 'Clé privée à saisir dans AUREL :' $token -ForegroundColor Yellow
Write-Host 'Ne partage pas cette clé. Le serveur démarre maintenant.' -ForegroundColor Yellow
Write-Host 'Ouvre AUREL sur ton telephone et connecte-le a ce serveur.' -ForegroundColor Green
Write-Host ''
& $node (Join-Path $PSScriptRoot 'server.mjs')
if ($LASTEXITCODE -ne 0) {
  Write-Host "Le serveur s'est arrêté avec une erreur ($LASTEXITCODE)." -ForegroundColor Red
  Read-Host 'Appuie sur Entrée pour fermer'
}
