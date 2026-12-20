[CmdletBinding()]
param(
    [string]$EngineRoot = 'D:\Hry\Epic\UE_5.8',
    [Parameter(Mandatory)][string]$OutputDirectory
)
$ErrorActionPreference = 'Stop'
$uat = Join-Path $EngineRoot 'Engine/Build/BatchFiles/RunUAT.bat'
if (!(Test-Path -LiteralPath $uat -PathType Leaf)) { throw "RunUAT not found: $uat" }

# A short build path avoids Windows compiler path-length limits.
$buildRoot = Join-Path $env:LOCALAPPDATA ('OperaciaKopanice/WindowsRelease-' + [guid]::NewGuid().ToString('N').Substring(0,8))
New-Item -ItemType Directory -Force $buildRoot,$OutputDirectory | Out-Null
$out = (Resolve-Path -LiteralPath $OutputDirectory).Path
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'OperaciaKopanice.uproject') -Destination $buildRoot
foreach ($folder in 'Config','Source','Content/Kopanice') {
    robocopy (Join-Path $PSScriptRoot $folder) (Join-Path $buildRoot $folder) /E /NP /NFL /NDL /NJH /NJS | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "Copy failed for $folder" }
}
$project = Join-Path $buildRoot 'OperaciaKopanice.uproject'
& $uat BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Development -build -cook -map=/Engine/Maps/Entry -stage -pak -package -archive "-archivedirectory=$out" -prereqs -utf8output -unattended
if ($LASTEXITCODE) { throw "BuildCookRun failed with exit code $LASTEXITCODE" }
Write-Host "Packaged game: $out"
