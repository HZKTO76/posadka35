# Assemble a new Win64 Development build. Keep every earlier build intact.
[CmdletBinding()]
param(
    [string]$Engine = $env:UE_ROOT,
    [string]$Output = (Join-Path $PSScriptRoot 'Saved/WindowsBuilds'),
    [switch]$PackageOnly,
    [switch]$ZipAfterSmoke
)
$ErrorActionPreference = 'Stop'
if ($PackageOnly -and $ZipAfterSmoke) { throw 'Choose either -PackageOnly or -ZipAfterSmoke.' }
if (-not $Engine) { $Engine = Join-Path $env:ProgramFiles 'Epic Games\UE_5.6' }
$UAT = Join-Path $Engine 'Engine/Build/BatchFiles/RunUAT.bat'
if (-not (Test-Path -LiteralPath $UAT -PathType Leaf)) { throw "Missing file: $UAT" }
$Project = Join-Path $PSScriptRoot 'Posadka35.uproject'
$Id = (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [Guid]::NewGuid().ToString('N').Substring(0,8)
$Archive = Join-Path $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output) $Id
$Log = Join-Path $PSScriptRoot "Saved/Logs/Posadka-Win64-$Id.log"
$ChapterLog = Join-Path $PSScriptRoot "Saved/Logs/Posadka-Chapters-$Id.log"

# Commandlets still import and validate the content. Only the DX12 game launches are optional.
& (Join-Path $PSScriptRoot 'Prepare.ps1') -Engine $Engine -ForPackage -Smoke:(-not $PackageOnly)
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

# Keep the same launch options in the staged directory and in the download.
$Launchers = @('Play-RX6600.cmd','Play-Chapters.cmd')
foreach ($Leaf in $Launchers) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $Leaf) -Destination $Root -ErrorAction Stop
}

if (-not $PackageOnly) {
    # Separate processes exercise mutually exclusive startup modes.
    function Test-PosadkaLaunch([string]$Mode, [string]$Report, [string[]]$Required) {
        $LaunchArgs = "-PosadkaSmoke -$Mode -PosadkaPackage -dx12 -unattended -nosplash -nosound -windowed -ResX=1280 -ResY=720 " + '-abslog="' + $Report + '"'
        $ExitCode = & (Join-Path $PSScriptRoot 'Invoke-PosadkaProcess.ps1') -Binary $Binary -WorkingDirectory (Split-Path -Parent $Binary) -Arguments $LaunchArgs -Log $Report
        if ($ExitCode -ne 0 -or -not (Test-Path -LiteralPath $Report -PathType Leaf) -or
            (Select-String -LiteralPath $Report -SimpleMatch -Pattern 'POSADKA_SMOKE_FAILED' -Quiet)) {
            throw "Win64 packaged game smoke test failed ($Mode, exit $ExitCode). Inspect $Report"
        }
        foreach ($Marker in @('POSADKA_SMOKE_OK') + $Required) {
            $Pattern = '\b' + [regex]::Escape($Marker) + '\b'
            if (-not (Select-String -LiteralPath $Report -Pattern $Pattern -Quiet)) {
                throw "Win64 packaged game smoke test failed ($Mode, missing $Marker). Inspect $Report"
            }
        }
    }
    Test-PosadkaLaunch 'PosadkaStory' $Log @('POSADKA_STORY_PAIR_OK','POSADKA_STORY_MUSIC_OK',
        'POSADKA_STORY_VOICES_OK takes=653','POSADKA_STORY_CARRY_OK')
    Test-PosadkaLaunch 'PosadkaChapters' $ChapterLog @('POSADKA_CHAPTER_START_OK cuts=6 page=1')
    Write-Host "Win64 Development ready: $Exe"
    Write-Host "Keep the entire Windows folder: $Root"
}

if ($PackageOnly -or $ZipAfterSmoke) {
    # Create the archive locally. ZipFile streams large IoStore containers without the
    # 2 GB per-file restriction of Windows PowerShell's Compress-Archive.
    Add-Type -AssemblyName System.IO.Compression
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $ZipPath = Join-Path $Archive "Posadka35-Win64-$Id.zip"
    $Draft = "$ZipPath.partial"
    $Zip = [IO.Compression.ZipFile]::Open($Draft, [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($Leaf in $Launchers) {
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($Zip, (Join-Path $Root $Leaf), "Windows/$Leaf")
        }
        $HasPrereqs = $false
        foreach ($File in Get-ChildItem -LiteralPath $Root -File -Recurse -Force) {
            $Name = $File.FullName.Substring($Root.Length + 1).Replace('\','/')
            if ($Name -notmatch '^(Posadka35\.exe$|Engine/|Posadka35/)') { continue }
            if ($Name -match '/(Saved|Intermediate)/|\.(pdb|log|dmp|ilk)$') { continue }
            if ($Name -match '^Engine/Extras/Redist/(.*/)?UE[45]?PrereqSetup_x64\.exe$' -and $File.Length -gt 0) {
                $HasPrereqs = $true
            }
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
                $Zip, $File.FullName, "Windows/$Name", [IO.Compression.CompressionLevel]::Fastest)
        }
        if (-not $HasPrereqs) { throw 'Missing Win64 prerequisites installer in Engine/Extras/Redist.' }
    } finally { $Zip.Dispose() }
    $Check = [IO.Compression.ZipFile]::OpenRead($Draft)
    try {
        $ExtractedBytes = ($Check.Entries | Measure-Object -Property Length -Sum).Sum
        foreach ($Leaf in $Launchers) {
            $Entry = $Check.GetEntry("Windows/$Leaf")
            if (-not $Entry -or $Entry.Length -eq 0) { throw "Missing ZIP launcher: $Leaf" }
        }
        foreach ($File in @($Exe, $Binary)) {
            $Name = $File.Substring($Root.Length + 1).Replace('\','/')
            if (-not $Check.GetEntry("Windows/$Name")) { throw "Missing ZIP entry: $Name" }
        }
    } finally { $Check.Dispose() }
    $Hash = (Get-FileHash -LiteralPath $Draft -Algorithm SHA256).Hash
    [IO.File]::Move($Draft, $ZipPath)
    $Bytes = (Get-Item -LiteralPath $ZipPath).Length
    [ordered]@{
        sha256 = $Hash
        downloadBytes = $Bytes
        extractedBytes = [long]$ExtractedBytes
        combinedBytes = [long]$ExtractedBytes + $Bytes
        within50GB = ([long]$ExtractedBytes + $Bytes -le 50000000000L)
        runtimeSmokePassed = [bool]$ZipAfterSmoke
    } | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $Archive 'package.json') -Encoding UTF8
    if ($PackageOnly) { Write-Host 'DX12 runtime checks skipped.' }
    else { Write-Host 'Editor, packaged story and campaign DX12 smoke checks passed before archiving.' }
    if ([long]$ExtractedBytes + $Bytes -gt 50000000000L) {
        Write-Warning 'ZIP and extracted files exceed 50 GB before runtime data.'
    }
    Write-Host "Win64 Development packaged. SHA256 $Hash"
    Write-Host "Download: $Bytes bytes. Extracted: $ExtractedBytes bytes. Together: $($Bytes + $ExtractedBytes) bytes plus runtime data."
    Write-Host "Archive: $ZipPath"
    return
}
