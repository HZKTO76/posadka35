# Run from a clean UE 5.6 Windows checkout. See Shots.md for the comparison protocol.
[CmdletBinding()]
param(
    [string]$Engine = $env:UE_ROOT,
    [ValidateSet('Before','After')][string]$Label = 'Before',
    [string]$Baseline,
    [switch]$Prepared
)
$ErrorActionPreference = 'Stop'
$Token = [guid]::NewGuid().ToString('N')
$Root = Join-Path $PSScriptRoot 'Saved\Shots'
$Run = Join-Path $Root $Token
[void][IO.Directory]::CreateDirectory($Run)
$Journal = Join-Path $Run 'shots.log'
function Write-ShotStatus([string]$Message) {
    $Time = [DateTime]::UtcNow.ToString('o')
    [IO.File]::AppendAllText($Journal, "$Time $Message" + [Environment]::NewLine)
    Write-Host $Message
}
Write-Host "Journal: $Journal"
$Phase = 'preflight'
try {
    Write-ShotStatus "Starting $Label run $Token"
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
    Write-ShotStatus "UE $($Version.MajorVersion).$($Version.MinorVersion).$($Version.PatchVersion) - $Label"
    if (-not $Prepared) {
        $Phase = 'prepare'
        Write-ShotStatus 'Preparing project: restore, build, import, smoke test.'
        & (Join-Path $PSScriptRoot 'Prepare.ps1') -Engine $Engine -Smoke *>&1 |
            ForEach-Object { Write-ShotStatus ([string]$_) }
    } else {
        Write-ShotStatus 'Using previously prepared project.'
    }
    $Phase = 'capture'

    $Log = Join-Path $Run 'capture.log'
    $Arguments = @(
        ('"' + $Project + '"'), '-game', '-PosadkaShots', "-P35Run=$Token",
        '-dx12', '-windowed', '-ForceRes', '-ResX=2560', '-ResY=1440', '-NoVSync',
        '-unattended', '-NoSplash', ('-abslog="' + $Log + '"')
    )
    Write-ShotStatus "Capturing 12 shots. Keep the game visible. Log: $Log"
    $ExitCode = & (Join-Path $PSScriptRoot 'Invoke-PosadkaProcess.ps1') -Binary $Editor -Arguments $Arguments -WorkingDirectory $PSScriptRoot -Log $Log -TimeoutMs 1800000
    if ($ExitCode -ne 0 -or -not (Test-Path -LiteralPath $Log -PathType Leaf) -or
        -not (Select-String -LiteralPath $Log -Pattern 'POSADKA_SHOTS_OK count=12\b' -Quiet) -or
        (Select-String -LiteralPath $Log -SimpleMatch -Pattern 'POSADKA_SHOTS_FAILED' -Quiet)) {
        throw "Shot run failed (exit $ExitCode). Inspect $Log"
    }
    $Phase = 'report'
    Write-ShotStatus 'Checking images, camera poses and frame times.'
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
    $Phase = 'archive'
    # Logs may contain machine paths, so the local ZIP only includes frames and metadata.
    $Files = @(Get-ChildItem -LiteralPath $Run -File | Where-Object { $_.Extension -in '.png','.csv','.json' })
    $Archive = Join-Path $Root ("$Label-$Token.zip")
    Compress-Archive -LiteralPath $Files.FullName -DestinationPath $Archive -CompressionLevel NoCompression
    Write-ShotStatus "Series: $Run"
    Write-ShotStatus "Share:  $Archive"
} catch {
    Write-ShotStatus "FAILED in $Phase. $($_.Exception.Message)"
    Write-ShotStatus $_.ScriptStackTrace
    throw
}
