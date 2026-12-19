# Launch each native mission in a fresh DX12 process and fail on the first bad start.
param(
    [string]$EngineRoot = 'D:\Hry\Epic\UE_5.8',
    [ValidateRange(1,10)][int]$Rounds = 2
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Editor = Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor.exe'
$Project = Join-Path $Root 'OperaciaKopanice.uproject'
$Logs = Join-Path $Root 'Saved/Logs'
New-Item -ItemType Directory -Force -Path $Logs | Out-Null
for ($Round=1; $Round -le $Rounds; $Round++) {
    foreach ($Mission in 0,1,2) {
        $Log = Join-Path $Logs ("Startup-$Mission-" + [guid]::NewGuid().ToString('N') + '.log')
        $Options = @($Project, '/Engine/Maps/Entry', '-game', '-dx12', '-OKQuickStart',
            "-OKMission=$Mission", '-RenderOffscreen', '-unattended', '-NoSound', '-NoSplash',
            '-Windowed', '-ForceRes', '-ResX=1600', '-ResY=900', '-Seconds=4',
            '-ExecCmds=r.Lumen.AsyncCompute', "-AbsLog=$Log")
        $Quoted = $Options | ForEach-Object { '"' + $_ + '"' }
        $Process = Start-Process -FilePath $Editor -ArgumentList $Quoted -PassThru -WindowStyle Hidden
        $null = $Process.Handle
        if (!$Process.WaitForExit(150000)) {
            Stop-Process -Id $Process.Id
            throw "Startup timeout. See $Log"
        }
        $Text = Get-Content -LiteralPath $Log -Raw
        if ($Process.ExitCode -ne 0 -or $Text -notmatch 'OK_RT_DRESSING:' -or
            $Text -notmatch 'r\.Lumen\.AsyncCompute\s*=\s*"?(0)\b' -or
            $Text -notmatch '\[\s*\d{2,3}\]LogExit: Exiting' -or
            $Text -match 'DXGI_ERROR|GPU Crashed|Fatal error|Failed to compile Material|Default Material will be used in game') {
            throw "Startup failed (exit $($Process.ExitCode)). See $Log"
        }
        Write-Host "Round $Round mission $Mission passed. $Log"
    }
}
