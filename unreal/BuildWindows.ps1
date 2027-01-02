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
if ([string]::IsNullOrWhiteSpace($Engine)) {
    if ([string]::IsNullOrWhiteSpace($env:ProgramFiles)) {
        throw 'Win64 packaging requires a Windows build host with Unreal Engine 5.6. Set UE_ROOT or pass -Engine for a custom installation.'
    }
    $Engine = Join-Path $env:ProgramFiles 'Epic Games\UE_5.6'
}
$UAT = Join-Path $Engine 'Engine/Build/BatchFiles/RunUAT.bat'
if (-not (Test-Path -LiteralPath $UAT -PathType Leaf)) { throw "Missing file: $UAT. Set UE_ROOT or pass -Engine pointing at the Unreal Engine 5.6 installation." }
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
# Inspect the player-facing bootstrap and the inner client before running
# either one. Read only PE headers, even for multi-GB builds.
# https://learn.microsoft.com/windows/win32/debug/pe-format
function Test-PosadkaWin64Image([string]$Path) {
    $Reader = [IO.BinaryReader]::new([IO.File]::OpenRead($Path))
    try {
        $Stream = $Reader.BaseStream
        if ($Stream.Length -lt 64 -or $Reader.ReadUInt16() -ne 0x5a4d) { return $false }
        $Stream.Position = 0x3c
        $Offset = [long]$Reader.ReadUInt32()
        if ($Offset -lt 64 -or $Offset + 24 -gt $Stream.Length) { return $false }
        $Stream.Position = $Offset
        # PE signature, AMD64 machine, COFF section count.
        if ($Reader.ReadUInt32() -ne 0x4550 -or $Reader.ReadUInt16() -ne 0x8664) { return $false }
        $Sections = $Reader.ReadUInt16()
        $Stream.Position = $Offset + 20
        $Optional = $Reader.ReadUInt16()
        $Flags = $Reader.ReadUInt16()
        # Complete PE32+ header and section table, executable image, not a DLL.
        $Table = $Offset + 24 + $Optional
        $TableEnd = $Table + 40 * $Sections
        if ($Sections -eq 0 -or $Optional -lt 112 -or $TableEnd -gt $Stream.Length -or
            ($Flags -band 0x2002) -ne 2 -or $Reader.ReadUInt16() -ne 0x20b) { return $false }

        # Offsets within the PE32+ optional header. Use 64-bit sums for
        # unsigned 32-bit fields even in Windows PowerShell 5.1.
        $Stream.Position = $Offset + 24 + 16
        $Entry = [long]$Reader.ReadUInt32()
        $Stream.Position = $Offset + 24 + 56
        $ImageSize = [long]$Reader.ReadUInt32()
        $Headers = [long]$Reader.ReadUInt32()
        if ($Headers -lt $TableEnd -or $Headers -gt $Stream.Length -or
            $Entry -lt $Headers -or $Entry -ge $ImageSize) { return $false }

        # A valid entry in the first section cannot prove that later
        # resources or data made it to disk. Check the entire table.
        $HasEntry = $false
        for ($Index = 0; $Index -lt $Sections; ++$Index) {
            $Section = $Table + 40 * $Index
            $Stream.Position = $Section + 8
            $VirtualSize = [long]$Reader.ReadUInt32()
            $Rva = [long]$Reader.ReadUInt32()
            $RawSize = [long]$Reader.ReadUInt32()
            $RawStart = [long]$Reader.ReadUInt32()
            if ($RawSize -eq 0) { continue } # Uninitialized data.
            if ($RawStart -lt $Headers -or $RawStart + $RawSize -gt $Stream.Length) { return $false }
            $Delta = $Entry - $Rva
            if ($Delta -ge 0 -and $Delta -lt $VirtualSize -and $Delta -lt $RawSize) {
                $Stream.Position = $Section + 36
                if ($Reader.ReadUInt32() -band 0x20000000) { $HasEntry = $true } # IMAGE_SCN_MEM_EXECUTE
            }
        }
        return $HasEntry
    } finally { $Reader.Dispose() }
}

foreach ($File in @($Exe,$Binary)) {
    if (-not (Test-Path -LiteralPath $File -PathType Leaf) -or (Get-Item -LiteralPath $File).Length -eq 0) {
        throw "Missing executable: $File"
    }
    if (-not (Test-PosadkaWin64Image $File)) { throw "Invalid Win64 executable header: $File" }
}
foreach ($Ext in @('pak','utoc','ucas')) {
    $Containers = @(Get-ChildItem -LiteralPath $Paks -Filter "*.$Ext" -File -Force)
    if ($Containers.Count -eq 0) { throw "Missing .$Ext in $Paks" }
    # A healthy first container must never hide an empty second chunk.
    foreach ($Container in $Containers) {
        if ($Container.Length -eq 0) { throw "Empty .$Ext container: $($Container.FullName)" }
    }
}

# Keep the same launch options in the staged directory and in the download.
$Launchers = @('Play-RX6600.cmd','Play-Chapters.cmd','Play-Studio.cmd','Play-Bank.cmd','Play-Cinema.cmd','Play-Apron.cmd','Play-Signal.cmd')
foreach ($Leaf in $Launchers) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $Leaf) -Destination $Root -ErrorAction Stop
}

function Get-PosadkaPayload {
    foreach ($File in Get-ChildItem -LiteralPath $Root -File -Recurse -Force) {
        $Name = $File.FullName.Substring($Root.Length + 1).Replace('\','/')
        if ($Name -notin $Launchers -and $Name -notmatch '^(Posadka35\.exe$|[^/]+\.dll$|Engine/|Posadka35/)') { continue }
        if ($Name -match '/(Saved|Intermediate)/|\.(pdb|log|dmp|ilk)$') { continue }
        [pscustomobject]@{ Name = "Windows/$Name"; Path = $File.FullName; Bytes = $File.Length }
    }
}

if ($PackageOnly -or $ZipAfterSmoke) {
    # Bind the download to the staged files before either client runs. Hash
    # streams rather than allocating an entire multi-GB IoStore container.
    $Expected = @{}
    $HasPrereqs = $false
    foreach ($Item in Get-PosadkaPayload) {
        if ($Item.Name -match '^Windows/Engine/Extras/Redist/(.*/)?UE[45]?PrereqSetup_x64\.exe$' -and $Item.Bytes -gt 0) {
            $HasPrereqs = $true
        }
        $Expected.Add($Item.Name, [pscustomobject]@{
            Name = $Item.Name
            Bytes = $Item.Bytes
            Hash = (Get-FileHash -LiteralPath $Item.Path -Algorithm SHA256).Hash
        })
    }
    if (-not $HasPrereqs) { throw 'Missing Win64 prerequisites installer in Engine/Extras/Redist.' }
    foreach ($Leaf in $Launchers) {
        if ($Expected["Windows/$Leaf"].Bytes -le 0) { throw "Missing ZIP launcher: $Leaf" }
    }
}

if (-not $PackageOnly) {
    # Reach the story via the same bootstrap players open. Its exit code
    # alone is insufficient: the game must write its own fresh log.
    # Keep a separate direct launch of the inner binary for chapters.
    function Test-PosadkaLaunch([string]$Program, [string]$Mode, [string]$Report, [string[]]$Required) {
        $LaunchArgs = "-PosadkaSmoke -$Mode -PosadkaPackage -dx12 -unattended -nosplash -nosound -windowed -ResX=1280 -ResY=720 " + '-abslog="' + $Report + '"'
        $ExitCode = & (Join-Path $PSScriptRoot 'Invoke-PosadkaProcess.ps1') -Binary $Program -WorkingDirectory (Split-Path -Parent $Program) -Arguments $LaunchArgs -Log $Report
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
    Test-PosadkaLaunch $Exe 'PosadkaStory' $Log @('POSADKA_STORY_PAIR_OK','POSADKA_STORY_MUSIC_OK',
        'POSADKA_STORY_VOICES_OK takes=653','POSADKA_STORY_CARRY_OK')
    Test-PosadkaLaunch $Binary 'PosadkaChapters' $ChapterLog @('POSADKA_CHAPTER_START_OK cuts=6 page=1',
        'POSADKA_CHAPTER_ENCORE_OK cuts=7 bell=1 page=1',
        'POSADKA_CHAPTER_STUDIO_OK frames=156 grip=2 page=1',
        'POSADKA_CHAPTER_ADVANCE_OK frames=360 slip=1 page=1',
        'POSADKA_CHAPTER_COURTESY_OK frames=480 hand=1 page=1',
        'POSADKA_CHAPTER_SUITE_OK frames=432 knocks=2 page=1',
        'POSADKA_CHAPTER_APRON_OK frames=1153 mute=1 call=1 page=1',
        'POSADKA_CHAPTER_LOT_OK frames=1176 mute=1 vika=1 page=1')
    if (-not $ZipAfterSmoke) {
        Write-Host "Win64 Development ready: $Exe"
        Write-Host "Keep the entire Windows folder: $Root"
    }
}

if ($PackageOnly -or $ZipAfterSmoke) {
    # Stream the local archive without Compress-Archive's per-file limit.
    $ZipPath = Join-Path $Archive "Posadka35-Win64-$Id.zip"
    $Draft = "$ZipPath.partial"
    $Payload = @(Get-PosadkaPayload)
    foreach ($Item in $Payload) {
        $Prior = $Expected[$Item.Name]
        if (-not $Prior -or $Prior.Name -cne $Item.Name -or $Prior.Bytes -ne $Item.Bytes) {
            throw "Staged payload changed: $($Item.Name)"
        }
    }
    if ($Payload.Count -ne $Expected.Count) { throw 'Staged payload changed: missing files.' }
    $OutputStream = [IO.File]::Open($Draft, [IO.FileMode]::CreateNew, [IO.FileAccess]::ReadWrite, [IO.FileShare]::None)
    try {
        try {
            $ExtractedBytes = & (Join-Path $PSScriptRoot 'Write-PosadkaArchive.ps1') -Destination $OutputStream -Payload $Payload -Expected $Expected
        } finally { $OutputStream.Dispose() }
        $Hash = (Get-FileHash -LiteralPath $Draft -Algorithm SHA256).Hash
        [IO.File]::Move($Draft, $ZipPath)
    } catch {
        # This invocation created the draft. Keep all staged files for diagnosis.
        [IO.File]::Delete($Draft)
        throw
    }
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
