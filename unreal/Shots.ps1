# Run from a clean UE 5.6 Windows checkout. See Shots.md for the comparison protocol.
[CmdletBinding()]
param(
    [string]$Engine = $env:UE_ROOT,
    [ValidateSet('Before','After')][string]$Label = 'Before',
    [string]$Baseline,
    [switch]$Prepared
)
$ErrorActionPreference = 'Stop'
if ($Label -eq 'After' -and -not $Baseline) { throw 'For After use -Baseline <Before directory>.' }
if ($Baseline -and -not (Test-Path -LiteralPath (Join-Path $Baseline 'cameras.csv') -PathType Leaf)) {
    throw "Cannot find cameras.csv in $Baseline"
}
if (-not $Engine) { $Engine = Join-Path $env:ProgramFiles 'Epic Games\UE_5.6' }
$Engine = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Engine)
$Project = Join-Path $PSScriptRoot 'Posadka35.uproject'
$Editor = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor.exe'
$Version = Get-Content -LiteralPath (Join-Path $Engine 'Engine\Build\Build.version') -Raw | ConvertFrom-Json
if ($Version.MajorVersion -ne 5 -or $Version.MinorVersion -ne 6) { throw 'This series requires UE 5.6.' }
if (-not (Test-Path -LiteralPath $Editor -PathType Leaf)) { throw "Missing $Editor" }
if (-not $Prepared) { & (Join-Path $PSScriptRoot 'Prepare.ps1') -Engine $Engine -Smoke }

$Token = [guid]::NewGuid().ToString('N')
$Root = Join-Path $PSScriptRoot 'Saved\Shots'
$Run = Join-Path $Root $Token
[void][IO.Directory]::CreateDirectory($Run)
$Log = Join-Path $Run 'capture.log'
$Arguments = @(
    ('"' + $Project + '"'), '-game', '-PosadkaShots', "-P35Run=$Token",
    '-dx12', '-windowed', '-ForceRes', '-ResX=2560', '-ResY=1440', '-NoVSync',
    '-unattended', '-NoSplash', ('-abslog="' + $Log + '"')
)
Write-Host "Capturing 12 shots. Keep the game visible. Log: $Log"
$Process = Start-Process -FilePath $Editor -WorkingDirectory $PSScriptRoot -ArgumentList $Arguments -PassThru
if (-not $Process.WaitForExit(1800000)) {
    throw "Timeout after 30 minutes. Check process $($Process.Id) and $Log"
}
if ($Process.ExitCode -ne 0 -or -not (Test-Path -LiteralPath $Log -PathType Leaf) -or
    -not (Select-String -LiteralPath $Log -Pattern 'POSADKA_SHOTS_OK count=12\b' -Quiet) -or
    (Select-String -LiteralPath $Log -SimpleMatch -Pattern 'POSADKA_SHOTS_FAILED' -Quiet)) {
    throw "Shot run failed (exit $($Process.ExitCode)). Inspect $Log"
}
$Rows = & (Join-Path $PSScriptRoot 'ShotReport.ps1') -Run $Run -Baseline $Baseline
$Rows | Format-Table shot, frame_p50_ms, cpu_p50_ms, gpu_p50_ms, gpu_samples -AutoSize | Out-Host
$Revision = 'unknown'
if (Get-Command git -CommandType Application -ErrorAction SilentlyContinue) {
    try {
        $Head = & git -C $PSScriptRoot rev-parse --verify HEAD 2>$null
        if ($LASTEXITCODE -eq 0) { $Revision = $Head }
    } catch { Write-Warning 'Git revision unavailable.' }
}
$Adapters = @()
if (Get-Command Get-CimInstance -ErrorAction SilentlyContinue) {
    try { $Adapters = @(Get-CimInstance Win32_VideoController -ErrorAction Stop | Select-Object Name,DriverVersion) }
    catch { Write-Warning 'Adapter inventory unavailable. See capture.log for the active D3D12 adapter.' }
}
[ordered]@{
    series = $Label; run = $Token; captured_utc = [DateTime]::UtcNow.ToString('o')
    head = $Revision; engine = "5.6.$($Version.PatchVersion)"; changelist = $Version.Changelist
    capture = 'UnrealEditor -game'; requested_rhi = 'D3D12'; installed_adapters = $Adapters
    warmup_frames = 180; samples_per_view = 120; width = 2560; height = 1440
} | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $Run 'run.json') -Encoding UTF8
# capture.log stays local. It can contain machine and account paths.
$Files = @(Get-ChildItem -LiteralPath $Run -File | Where-Object { $_.Extension -in '.png','.csv','.json' })
$Archive = Join-Path $Root ("$Label-$Token.zip")
Compress-Archive -LiteralPath $Files.FullName -DestinationPath $Archive -CompressionLevel NoCompression
Write-Host "Series: $Run"
Write-Host "Share:  $Archive"
