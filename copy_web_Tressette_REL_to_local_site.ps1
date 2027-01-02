$ErrorActionPreference = 'Stop'

$source = Join-Path $PSScriptRoot 'build-tressette-webrel'
$dest = 'D:\Projects\go-lang\invido-site\invido-site\static\invido\web\tressette'

# controlla sorgente e destinazione prima di eliminare qualcosa
if (-not (Test-Path "$source\index.html") -or -not (Test-Path "$source\tressette_*.*")) {
    throw "Web release build not found or incomplete in $source"
}
$destParent = Split-Path $dest -Parent
if (-not (Test-Path $destParent -PathType Container)) {
    throw "Destination parent folder not found: $destParent"
}

# unica conferma per eliminazione e copia
Write-Host "Source:      $source"
Get-ChildItem "$source\index.html", "$source\tressette_*.*" | ForEach-Object { Write-Host "  $($_.Name)" }
Write-Host "Destination: $dest"
$answer = Read-Host 'Delete the old files in the destination and copy the new version? (y/N)'
if ($answer -notin 'y', 'yes') {
    Write-Host 'Operation cancelled.'
    exit 1
}

# la prima volta la destinazione non esiste ancora
if (-not (Test-Path $dest -PathType Container)) {
    New-Item -ItemType Directory $dest | Out-Null
}

# elimina la vecchia versione
Remove-Item "$dest\*.*" -Force

# copia la wasm app anche dove viene creato il sito invido.it
Copy-Item "$source\index.html" $dest -PassThru | ForEach-Object { $_.Name }
Copy-Item "$source\tressette_*.*" $dest -PassThru | ForEach-Object { $_.Name }

Write-Host "Copy completed successfully." -ForegroundColor Green
