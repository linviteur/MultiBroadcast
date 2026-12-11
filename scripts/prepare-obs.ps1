# Prepares an obs-studio source checkout to build MultiBroadcast:
#  - replaces OBS's "frontend" folder with our app (keeping frontend/api),
#  - replaces the plugin list with our trimmed list,
#  - removes the test plugin from the build.
param(
    [Parameter(Mandatory)] [string] $ObsDir,
    [Parameter(Mandatory)] [string] $AppDir,
    [Parameter(Mandatory)] [string] $IntegrationDir
)
$ErrorActionPreference = 'Stop'

$frontend = Join-Path $ObsDir 'frontend'
$apiBackup = Join-Path $ObsDir 'frontend-api-backup'

if (Test-Path $apiBackup) { Remove-Item $apiBackup -Recurse -Force }
Copy-Item (Join-Path $frontend 'api') $apiBackup -Recurse
Remove-Item $frontend -Recurse -Force
Copy-Item $AppDir $frontend -Recurse
Copy-Item $apiBackup (Join-Path $frontend 'api') -Recurse
Remove-Item $apiBackup -Recurse -Force

Copy-Item (Join-Path $IntegrationDir 'plugins-CMakeLists.txt') (Join-Path $ObsDir 'plugins/CMakeLists.txt') -Force

$top = Join-Path $ObsDir 'CMakeLists.txt'
$content = Get-Content $top -Raw
$content = $content -replace 'add_subdirectory\(test/test-input\)\r?\n', ''
Set-Content -Path $top -Value $content -NoNewline

Write-Host "OBS source tree prepared for MultiBroadcast."
