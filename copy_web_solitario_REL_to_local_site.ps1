$ErrorActionPreference = 'Stop'

$source = Join-Path $PSScriptRoot 'build-webrel'
$dest = 'D:\Projects\go-lang\invido-site\invido-site\static\invido\web\solitario'

# controlla sorgente e destinazione prima di eliminare qualcosa
if (-not (Test-Path "$source\index.html") -or -not (Test-Path "$source\solitario_*.*")) {
    throw "Web release build not found or incomplete in $source"
}
if (-not (Test-Path $dest -PathType Container)) {
    throw "Destination folder not found: $dest"
}

# unica conferma per eliminazione e copia
Write-Host "Source:      $source"
Get-ChildItem "$source\index.html", "$source\solitario_*.*" | ForEach-Object { Write-Host "  $($_.Name)" }
Write-Host "Destination: $dest"
$answer = Read-Host 'Delete the old files in the destination and copy the new version? (y/N)'
if ($answer -notin 'y', 'yes') {
    Write-Host 'Operation cancelled.'
    exit 1
}

# elimina la vecchia versione
Remove-Item "$dest\*.*" -Force

# copia la wasm app anche dove viene creato il sito invido.it
Copy-Item "$source\index.html" $dest -PassThru | ForEach-Object { $_.Name }
Copy-Item "$source\solitario_*.*" $dest -PassThru | ForEach-Object { $_.Name }

Write-Host "Copy completed successfully." -ForegroundColor Green
