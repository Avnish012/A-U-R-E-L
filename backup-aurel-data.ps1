param(
  [Parameter(Mandatory=$true)][string]$DataDir,
  [string]$BackupDir = (Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'AUREL Media Backups'),
  [int]$Keep = 20
)
$ErrorActionPreference = 'Stop'
try {
  $data = [IO.Path]::GetFullPath($DataDir)
  $backup = [IO.Path]::GetFullPath($BackupDir)
  if ($backup.Equals($data, [StringComparison]::OrdinalIgnoreCase) -or $backup.StartsWith($data.TrimEnd('\') + '\', [StringComparison]::OrdinalIgnoreCase) -or $data.StartsWith($backup.TrimEnd('\') + '\', [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Le dossier de sauvegarde doit être séparé du dossier de données.'
  }
  if (-not (Test-Path -LiteralPath $data -PathType Container)) {
    Write-Host 'Aucune donnée AUREL à sauvegarder pour le moment.'
    exit 0
  }
  $files = @(Get-ChildItem -LiteralPath $data -Force -Recurse -File | Where-Object { $_.Name -ne 'server.pid' })
  if ($files.Count -eq 0) {
    Write-Host 'Aucune donnée AUREL à sauvegarder pour le moment.'
    exit 0
  }
  New-Item -ItemType Directory -Path $backup -Force | Out-Null
  $stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
  $archive = Join-Path $backup ("AUREL-data-" + $stamp + ".zip")
  if (Test-Path -LiteralPath $archive) { $archive = Join-Path $backup ("AUREL-data-" + $stamp + "-" + [guid]::NewGuid().ToString('N').Substring(0,6) + ".zip") }
  Add-Type -AssemblyName System.IO.Compression.FileSystem
  [IO.Compression.ZipFile]::CreateFromDirectory($data, $archive, [IO.Compression.CompressionLevel]::Optimal, $false)
  $item = Get-Item -LiteralPath $archive
  Write-Host ("Sauvegarde créée : " + $item.FullName) -ForegroundColor Green
  Write-Host ("Taille : " + [math]::Round($item.Length / 1MB, 2) + " Mo")
  Get-ChildItem -LiteralPath $backup -Filter 'AUREL-data-*.zip' -File |
    Sort-Object LastWriteTime -Descending |
    Select-Object -Skip ([Math]::Max(1, $Keep)) |
    Remove-Item -Force
  exit 0
} catch {
  Write-Host ("ÉCHEC DE LA SAUVEGARDE : " + $_.Exception.Message) -ForegroundColor Red
  exit 1
}