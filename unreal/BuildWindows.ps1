# Assemble a new Win64 Development build. Keep every earlier build intact.
[CmdletBinding()]
param(
    [string]$Engine = $env:UE_ROOT,
    [string]$Output = (Join-Path $PSScriptRoot 'Saved/WindowsBuilds')
)
$ErrorActionPreference = 'Stop'
if (-not $Engine) { $Engine = Join-Path $env:ProgramFiles 'Epic Games\UE_5.6' }
$UAT = Join-Path $Engine 'Engine/Build/BatchFiles/RunUAT.bat'
if (-not (Test-Path -LiteralPath $UAT -PathType Leaf)) { throw "Missing file: $UAT" }
$Project = Join-Path $PSScriptRoot 'Posadka35.uproject'
$Id = (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [Guid]::NewGuid().ToString('N').Substring(0,8)
$Archive = Join-Path $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output) $Id
$Log = Join-Path $PSScriptRoot "Saved/Logs/Posadka-Win64-$Id.log"

& (Join-Path $PSScriptRoot 'Prepare.ps1') -Engine $Engine -Smoke
$Options = @('BuildCookRun', "-project=$Project", '-noP4', '-unattended', '-utf8output',
             '-platform=Win64', '-clientconfig=Development', '-build', '-cook', '-stage',
             '-pak', '-iostore', '-prereqs', '-archive', "-archivedirectory=$Archive")
& $UAT @Options
if ($LASTEXITCODE -ne 0) { throw "Win64 BuildCookRun failed ($LASTEXITCODE)" }

$Root = Join-Path $Archive 'Windows'
$Game = Join-Path $Root 'Posadka35'
$Exe = Join-Path $Root 'Posadka35.exe'
$Binary = Join-Path $Game 'Binaries/Win64/Posadka35.exe'
$Paks = Join-Path $Game 'Content/Paks'
foreach ($File in @($Exe,$Binary)) {
    if (-not (Test-Path -LiteralPath $File -PathType Leaf) -or (Get-Item -LiteralPath $File).Length -eq 0) {
        throw "Missing executable: $File"
    }
}
foreach ($Ext in @('pak','utoc','ucas')) {
    $Containers = @(Get-ChildItem -LiteralPath $Paks -Filter "*.$Ext" -File | Where-Object { $_.Length -gt 0 })
    if ($Containers.Count -eq 0) { throw "Missing .$Ext in $Paks" }
}

# Launch the cooked game directly. Its log must belong to this run.
$LaunchArgs = '-PosadkaSmoke -dx12 -unattended -nosplash -nosound -windowed -ResX=1280 -ResY=720 -abslog="' + $Log + '"'
$ExitCode = & (Join-Path $PSScriptRoot 'Invoke-PosadkaProcess.ps1') -Binary $Binary -WorkingDirectory (Split-Path -Parent $Binary) -Arguments $LaunchArgs -Log $Log
if ($ExitCode -ne 0 -or -not (Test-Path -LiteralPath $Log -PathType Leaf) -or
    -not (Select-String -LiteralPath $Log -Pattern 'POSADKA_SMOKE_OK\b' -Quiet) -or
    (Select-String -LiteralPath $Log -SimpleMatch -Pattern 'POSADKA_SMOKE_FAILED' -Quiet)) {
    throw "Win64 packaged game smoke test failed (exit $ExitCode). Inspect $Log"
}
Write-Host "Win64 Development ready: $Exe"
Write-Host "Keep the entire Windows folder: $Root"
