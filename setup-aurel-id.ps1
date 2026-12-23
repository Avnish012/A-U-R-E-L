$ErrorActionPreference = "Stop"
$server = "http://127.0.0.1:8096"
Write-Host ""
Write-Host "AUREL ID - création du compte privé" -ForegroundColor Magenta
try {
    $state = Invoke-RestMethod -Uri "$server/api/auth/status" -TimeoutSec 5
} catch {
    Write-Host "Le serveur AUREL doit être démarré avant de créer le compte." -ForegroundColor Red
    Read-Host "Appuyez sur Entrée pour fermer"
    exit 1
}
if ($state.configured) {
    Write-Host "AUREL ID est déjà configuré. Utilisez votre identifiant existant." -ForegroundColor Yellow
    Read-Host "Appuyez sur Entrée pour fermer"
    exit 0
}
$username = Read-Host "Choisissez votre identifiant"
$secure = Read-Host "Choisissez un mot de passe (12 caractères minimum)" -AsSecureString
$ptr = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($secure)
try {
    $password = [Runtime.InteropServices.Marshal]::PtrToStringBSTR($ptr)
    $payload = @{ username = $username; password = $password } | ConvertTo-Json
    $result = Invoke-RestMethod -Method Post -Uri "$server/api/auth/setup" -ContentType "application/json" -Body $payload -TimeoutSec 15
    Write-Host ""
    Write-Host "Compte AUREL ID créé sur ce PC." -ForegroundColor Green
    Write-Host "Identifiant : $($result.account.username)"
    Write-Host "Les données du compte restent dans le dossier local data d'AUREL."
} catch {
    Write-Host "Création impossible : $($_.Exception.Message)" -ForegroundColor Red
} finally {
    if ($ptr -ne [IntPtr]::Zero) { [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($ptr) }
    $password = $null
    $payload = $null
}
Read-Host "Appuyez sur Entrée pour fermer"
