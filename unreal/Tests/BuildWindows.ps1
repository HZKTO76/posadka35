# Offline control-flow test only. No UE, Windows binaries, network, or GPU required.
param([switch]$Zip64)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$Source = Split-Path -Parent $PSScriptRoot
$Tmp = Join-Path ([IO.Path]::GetTempPath()) ("P35 packaging " + [guid]::NewGuid().ToString('N'))
$Tools = Join-Path $Tmp 'Engine/Build/BatchFiles'
[void][IO.Directory]::CreateDirectory($Tools)

# Replace only the external batch entrypoint in a fresh copy, so this works on Linux too.
$Script = [IO.File]::ReadAllText((Join-Path $Source 'BuildWindows.ps1')).Replace('RunUAT.bat','Fixture.ps1')
$Build = Join-Path $Tmp 'BuildWindows.ps1'
[IO.File]::WriteAllText($Build, $Script)
$ExpectedLaunchers = @('Play-RX6600.cmd','Play-Chapters.cmd','Play-Studio.cmd','Play-Bank.cmd','Play-Cinema.cmd','Play-Apron.cmd','Play-Signal.cmd')
foreach ($Leaf in ($ExpectedLaunchers + 'Write-PosadkaArchive.ps1')) {
    Copy-Item -LiteralPath (Join-Path $Source $Leaf) -Destination $Tmp
}
if (-not (Select-String -LiteralPath (Join-Path $Tmp 'Play-Chapters.cmd') -Pattern '^start .*Posadka35\.exe" .*\-PosadkaChapters\b' -Quiet)) {
    throw 'Chapter launcher must start the packaged campaign'
}
foreach ($Mode in 'Cinema','Apron') {
    $Launcher = [IO.File]::ReadAllText((Join-Path $Tmp "Play-$Mode.cmd"))
    $Other = if ($Mode -eq 'Cinema') { 'Apron' } else { 'Cinema' }
    if ($Launcher -notmatch ('(?m)^start .*Posadka35\.exe" -PosadkaChapters -Posadka'+$Mode+'Trial %concert% -dx12 ') -or
        $Launcher -notmatch 'choice /C 123Q ' -or $Launcher -notmatch 'if errorlevel 4 goto done' -or
        $Launcher -notmatch 'if errorlevel 3 goto returned\s+if errorlevel 2 goto free\s+set "concert="\s+goto launch' -or
        $Launcher -notmatch ':free\s+set "concert=-PosadkaFreeSet"\s+goto launch' -or
        $Launcher -notmatch ':returned\s+set "concert=-PosadkaReturnedTickets"\s+:launch' -or
        $Launcher -match "Posadka(Studio|Bank|$Other)Trial" -or
        (Select-String -LiteralPath (Join-Path $Tmp 'Play-Chapters.cmd') -Pattern "Posadka${Mode}Trial" -Quiet)) {
        throw "The $Mode trial must isolate all three concert outcomes from the campaign."
    }
}
# CHOICE sets a one-based exit code. IF ERRORLEVEL n also accepts larger numbers,
# so check order as well as the exact flags on each path, including the empty first one.
$Signal = [IO.File]::ReadAllLines((Join-Path $Tmp 'Play-Signal.cmd'))
$Labels = @($Signal | ForEach-Object { if ($_ -match '^echo ([1-6Q]) +') { $Matches[1] } })
$Choices = @($Signal | Where-Object { $_ -match '^choice /C 123456Q /N /M ' })
$Start = @($Signal | Where-Object { $_ -match '^start ' })
$Baseline = [IO.File]::ReadAllLines((Join-Path $Tmp 'Play-Apron.cmd')) | Where-Object { $_ -match '^start ' }
$SignalStart = $Baseline.Replace('-PosadkaApronTrial %concert%', '-PosadkaSignalTrial %route%')
if (($Labels -join '') -cne '123456Q' -or $Choices.Count -ne 1 -or $Start.Count -ne 1 -or
    $Start[0] -cne $SignalStart) {
    throw 'Expected a six-route signal trial with the campaign client.'
}
$Row = [Array]::IndexOf($Signal, $Choices[0])
if ($Signal[$Row+1] -ne 'if errorlevel 7 goto done' -or $Signal[$Row+2] -ne 'if not errorlevel 1 goto done' -or
    $Signal[$Row+9] -ne ':launch' -or $Signal[$Row+10] -ne $Start[0] -or $Signal[$Row+11] -ne ':done') {
    throw 'Cancel and Q must skip the signal trial entirely.'
}
$Routes = @('', '-PosadkaFreeSet', '-PosadkaReturnedTickets',
    '-PosadkaPost', '-PosadkaFreeSet -PosadkaPost', '-PosadkaReturnedTickets -PosadkaPost')
foreach ($Option in 6..1) {
    $Expected = 'if errorlevel {0} (set "route={1}" & goto launch)' -f $Option, $Routes[$Option-1]
    if ($Signal[$Row+9-$Option] -cne $Expected) { throw "Wrong signal route for menu option $Option" }
}
foreach ($OtherLauncher in Get-ChildItem -LiteralPath $Tmp -Filter 'Play-*.cmd') {
    if ($OtherLauncher.Name -ne 'Play-Signal.cmd' -and
        (Select-String -LiteralPath $OtherLauncher.FullName -Pattern '-Posadka(SignalTrial|Post)\b' -Quiet)) {
        throw "Signal trial flags leaked into $($OtherLauncher.Name)"
    }
}
$Trial = (Get-Content -LiteralPath (Join-Path $Tmp 'Play-Studio.cmd') | Where-Object { $_ -match '^start ' })
$Bank = (Get-Content -LiteralPath (Join-Path $Tmp 'Play-Bank.cmd') | Where-Object { $_ -match '^start ' })
if ($Bank -notmatch 'Posadka35\.exe" -PosadkaChapters -PosadkaBankTrial\b' -or
    $Bank -match 'PosadkaStudioTrial' -or $Trial -match 'PosadkaBankTrial' -or
    (Select-String -LiteralPath (Join-Path $Tmp 'Play-Chapters.cmd') -Pattern 'PosadkaBankTrial' -Quiet)) {
    throw 'The bank trial must not load or modify the regular profile.'
}
if ($Trial -notmatch 'Posadka35\.exe" -PosadkaChapters -PosadkaStudioTrial\b' -or
    (Select-String -LiteralPath (Join-Path $Tmp 'Play-Chapters.cmd') -Pattern 'PosadkaStudioTrial' -Quiet)) {
    throw 'The studio trial and the saved campaign need independent launchers.'
}
@'
param($Engine, [switch]$Smoke, [switch]$ForPackage, [switch]$Play)
if (-not $ForPackage -or $Play) { throw 'Package must prepare story assets without manual play' }
if ($Smoke.IsPresent -eq $Only) { throw 'Unexpected editor smoke mode.' }
if ($Fault -eq 'import') { throw 'Fixture import failed' }
'@ | Set-Content -LiteralPath (Join-Path $Tmp 'Prepare.ps1')
@'
param($Binary,$WorkingDirectory,$Arguments,$Log)
if ($Only) { throw 'Unexpected packaged game launch.' }
$Chapters = $Arguments -match '\B-PosadkaChapters\b'
$Story = $Arguments -match '\B-PosadkaStory\b'
if ($Chapters -eq $Story -or $Arguments -notmatch '\B-PosadkaSmoke\b' -or
    $Arguments -notmatch '\B-PosadkaPackage\b') {
    throw 'Missing packaged witness check'
}
if (-not $Arguments.Contains('-abslog="' + $Log + '"') -or (Test-Path -LiteralPath $Log)) {
    throw 'Every launch must use a fresh log'
}
$Folder = if ($Story) { 'Windows' } else { 'Windows/Posadka35/Binaries/Win64' }
$Relative = $WorkingDirectory.Replace('\','/')
if (-not $Relative.EndsWith('/'+$Folder) -or $Binary -cne (Join-Path $WorkingDirectory 'Posadka35.exe')) {
    throw "Incorrect packaged entry point for $Arguments"
}
$Runs.Add($Story)
if ($Chapters) {
    if ($Fault -eq 'chapterLaunch') { return 9 }
    if ($Fault -eq 'chapterSilent') { return 0 }
    # Both clients report success even if a staged file changes behind them.
    $Stage = [IO.Path]::GetFullPath((Join-Path $WorkingDirectory '../../..'))
    $Chunk = Join-Path $Stage 'Posadka35/Content/Paks/second.ucas'
    if ($Fault -eq 'lostChunk') { [IO.File]::Delete($Chunk) }
    if ($Fault -eq 'addedChunk') { [IO.File]::Copy($Chunk, (Join-Path $Stage 'Posadka35/Content/Paks/extra.ucas')) }
    if ($Fault -eq 'shortClient') { [IO.File]::WriteAllText($Binary, '') }
    if ($Fault.StartsWith('flip/')) {
        $Path = Join-Path $Stage $Fault.Substring(5)
        $Bytes = [IO.File]::ReadAllBytes($Path)
        $Bytes[0] = $Bytes[0] -bxor 1
        [IO.File]::WriteAllBytes($Path, $Bytes)
    }
    [IO.File]::WriteAllText((Join-Path $Stage 'Posadka35/Saved/client.log'),'Runtime only')
    $Message = 'POSADKA_SMOKE_OK'
    if ($Fault -ne 'chapterMissing') { $Message += ' POSADKA_CHAPTER_START_OK cuts=6 page=1' }
    if ($Fault -eq 'chapterWrongPage') { $Message += '0' }
    if ($Fault -ne 'garageMissing') { $Message += ' POSADKA_CHAPTER_ENCORE_OK cuts=7 bell=1 page=1' }
    if ($Fault -eq 'garageWrongPage') { $Message += '0' }
    if ($Fault -eq 'garageNoBell') { $Message = $Message.Replace('bell=1','bell=0') }
    if ($Fault -ne 'studioMissing') { $Message += ' POSADKA_CHAPTER_STUDIO_OK frames=156 grip=2 page=1' }
    if ($Fault -eq 'studioNoHold') { $Message = $Message.Replace('grip=2','grip=1') }
    if ($Fault -eq 'studioShort') { $Message = $Message.Replace('frames=156','frames=155') }
    if ($Fault -eq 'studioWrongPage') { $Message += '0' }
    if ($Fault -ne 'advanceMissing') { $Message += ' POSADKA_CHAPTER_ADVANCE_OK frames=360 slip=1 page=1' }
    if ($Fault -eq 'advanceNoSlip') { $Message = $Message.Replace('slip=1','slip=0') }
    if ($Fault -eq 'advanceShort') { $Message = $Message.Replace('frames=360','frames=359') }
    if ($Fault -eq 'advanceWrongPage') { $Message += '0' }
    if ($Fault -ne 'courtesyMissing') { $Message += ' POSADKA_CHAPTER_COURTESY_OK frames=480 hand=1 page=1' }
    if ($Fault -eq 'courtesyNoHand') { $Message = $Message.Replace('hand=1','hand=0') }
    if ($Fault -eq 'courtesyShort') { $Message = $Message.Replace('frames=480','frames=479') }
    if ($Fault -eq 'courtesyWrongPage') { $Message += '0' }
    if ($Fault -ne 'suiteMissing') { $Message += ' POSADKA_CHAPTER_SUITE_OK frames=432 knocks=2 page=1' }
    if ($Fault -eq 'suiteOneKnock') { $Message = $Message.Replace('knocks=2','knocks=1') }
    if ($Fault -eq 'suiteShort') { $Message = $Message.Replace('frames=432','frames=431') }
    if ($Fault -eq 'suiteWrongPage') { $Message += '0' }
    if ($Fault -ne 'apronMissing') { $Message += ' POSADKA_CHAPTER_APRON_OK frames=1153 mute=1 call=1 page=1' }
    if ($Fault -eq 'apronLate') { $Message = $Message.Replace('mute=1','mute=0') }
    if ($Fault -eq 'apronNoCall') { $Message = $Message.Replace('call=1','call=0') }
    if ($Fault -eq 'apronShort') { $Message = $Message.Replace('frames=1153','frames=1152') }
    if ($Fault -eq 'apronWrongPage') { $Message += '0' }
    if ($Fault -ne 'lotMissing') { $Message += ' POSADKA_CHAPTER_LOT_OK frames=1176 mute=1 vika=1 page=1' }
    if ($Fault -eq 'lotLate') { $Message = $Message.Replace('1176 mute=1','1176 mute=0') }
    if ($Fault -eq 'lotNoVika') { $Message = $Message.Replace('vika=1','vika=0') }
    if ($Fault -eq 'lotShort') { $Message = $Message.Replace('frames=1176','frames=1175') }
    if ($Fault -eq 'lotWrongPage') { $Message += '0' }
    if ($Fault -eq 'chapterConflict') { $Message += ' POSADKA_SMOKE_FAILED' }
    [IO.File]::WriteAllText($Log, $Message)
    return 0
}
if ($Fault -eq 'launch') { return 7 }
if ($Fault -eq 'silent') { return 0 }
$Message = ''
if ($Fault -ne 'pairOnly') { $Message += ' POSADKA_SMOKE_OK' }
if ($Fault -ne 'pair') { $Message += ' POSADKA_STORY_PAIR_OK' }
if ($Fault -ne 'carry') { $Message += ' POSADKA_STORY_CARRY_OK' }
if ($Fault -eq 'shortBank') { $Message += ' POSADKA_STORY_VOICES_OK takes=652' }
elseif ($Fault -eq 'prefix') { $Message += ' POSADKA_STORY_VOICES_OK takes=6530' }
elseif ($Fault -ne 'voices') { $Message += ' POSADKA_STORY_VOICES_OK takes=653' }
if ($Fault -ne 'music') { $Message += ' POSADKA_STORY_MUSIC_OK' }
if ($Fault -eq 'conflict') { $Message += ' POSADKA_SMOKE_FAILED' }
[IO.File]::WriteAllText($Log, $Message)
return 0
'@ | Set-Content -LiteralPath (Join-Path $Tmp 'Invoke-PosadkaProcess.ps1')
@'
foreach ($Flag in 'BuildCookRun','-platform=Win64','-prereqs','-cook','-pak','-iostore','-archive') {
    if ($args -notcontains $Flag) { throw "Missing option $Flag" }
}
if ($Fault -eq 'uat') { exit 7 }
$Stage = Join-Path ($args[-1] -replace '^-archivedirectory=', '') 'Windows'
foreach ($Name in 'Posadka35.exe','Posadka35/Binaries/Win64/Posadka35.exe',
    'Posadka35/Content/Paks/game.pak','Posadka35/Content/Paks/game.utoc','Posadka35/Content/Paks/game.ucas',
    'Posadka35/Content/Paks/second.ucas','Posadka35/Content/Paks/second.utoc',
    'Posadka35/Content/Paks/second.pak','bootstrap.dll',
    'Engine/Extras/Redist/en-us/UEPrereqSetup_x64.exe','Engine/Binaries/runtime.dll',
    'Manifest.txt','Posadka35/Saved/private.txt','Posadka35/Binaries/game.pdb','Engine/debug.log') {
    if ($Fault.StartsWith('missing/') -and $Name.EndsWith($Fault.Substring(8))) { continue }
    $Path = Join-Path $Stage $Name
    [void][IO.Directory]::CreateDirectory((Split-Path -Parent $Path))
    $Data = if ($Fault -and $Name.EndsWith($Fault)) { '' } else { 'synthetic test only' }
    if ($Data -and $Name.EndsWith('Posadka35.exe')) {
        # Two file-backed sections and a virtual-only tail. No runnable code.
        $Image = [byte[]]::new(1536)
        function Set-Field([int]$At, [uint32]$Value) {
            [BitConverter]::GetBytes($Value).CopyTo($Image, $At)
        }
        $Image[0]=0x4d; $Image[1]=0x5a; $Image[0x3c]=0x80
        $Image[128]=0x50; $Image[129]=0x45
        $Image[132]=0x64; $Image[133]=0x86; $Image[134]=3
        $Image[148]=240; $Image[150]=2; $Image[152]=11; $Image[153]=2
        Set-Field 168 0x1010  # AddressOfEntryPoint
        Set-Field 208 0x4000  # SizeOfImage
        Set-Field 212 512     # SizeOfHeaders
        # Section headers begin at 128 + 24 + 240. For the first section,
        # raw padding after the virtual extent is not an entry location.
        foreach ($I in 0,1,2) {
            $Base = 392 + 40 * $I
            Set-Field ($Base + 8) 384
            Set-Field ($Base + 12) (4096 * ($I + 1))
            if ($I -lt 2) {
                Set-Field ($Base + 16) 512
                Set-Field ($Base + 20) (512 * ($I + 1))
            }
            Set-Field ($Base + 36) 0x40000040
        }
        Set-Field 428 0x60000020
        $Target = if ($Name -eq 'Posadka35.exe') { 'bootstrap' } else { 'game' }
        # An entry can also be the last initialized byte of a later section.
        if ($Target -eq 'game' -and -not $Fault.StartsWith("$Target/")) {
            Set-Field 428 0x40000040
            Set-Field 468 0x60000020
            Set-Field 440 512
            Set-Field 168 0x21ff
        }
        if ($Fault.StartsWith("$Target/")) {
            switch ($Fault.Split('/')[1]) {
                'text'     { $Image[0]=0 }
                'short'    { $Image=$Image[0..20] }
                'offset'   { $Image[63]=0xff }
                'sig'      { $Image[128]=0 }
                'arm64'    { $Image[133]=0xaa }
                'dll'      { $Image[151]=0x20 }
                'object'   { $Image[150]=0 }
                'pe32'     { $Image[153]=1 }
                'sections' { $Image[134]=96 }
                'truncated' { $Image=$Image[0..1534] }
                'noPayload' { $Image=$Image[0..511] }
                'missingEntry' { Set-Field 168 0 }
                'nonExecutable' { Set-Field 428 0x40000040 }
                'headerEntry' { Set-Field 404 0; Set-Field 168 128 }
                'entryAtImageEnd' { Set-Field 208 0x1010 }
                'dataEntry' { Set-Field 168 0x2000 }
                'virtualEntry' { Set-Field 168 0x3000; Set-Field 508 0x60000020 }
                'entryPadding' { Set-Field 168 0x1180 }
                'entryPastRaw' { Set-Field 400 768; Set-Field 168 0x1200 }
                'entryOutside' { Set-Field 168 0x4000 }
                'sectionInHeader' { Set-Field 452 128 }
                'lateOffset' { Set-Field 452 ([uint32]::MaxValue) }
                'lateLength' { Set-Field 448 ([uint32]::MaxValue) }
                'shortHeader' { Set-Field 212 511 }
                'headerPastEnd' { Set-Field 212 1537 }
                'empty'    { $Image[134]=0 }
                'optional' { $Image[148]=0 }
            }
        }
        [IO.File]::WriteAllBytes($Path, $Image)
    } else { [IO.File]::WriteAllText($Path, $Data) }
}
exit 0
'@ | Set-Content -LiteralPath (Join-Path $Tools 'Fixture.ps1')

$Counts = @{ Ready = 0; Rejected = 0 }
function Test-Package([bool]$Only, [string]$Fault = '', [string]$Expected = '', [bool]$Tested = $false) {
    $Output = Join-Path $Tmp ([guid]::NewGuid().ToString('N'))
    try {
        Invoke-PackageCase $Output $Only $Fault $Expected $Tested
        if ($Expected) { ++$Counts.Rejected } else { ++$Counts.Ready }
    }
    finally {
        # Release just this test case, including its synthetic Windows directory.
        if ([IO.Directory]::Exists($Output)) { [IO.Directory]::Delete($Output, $true) }
    }
}

function Invoke-PackageCase([string]$Output, [bool]$Only, [string]$Fault, [string]$Expected, [bool]$Tested) {
    $Runs = [System.Collections.Generic.List[bool]]::new()
    $Failure = ''
    try { & $Build -Engine $Tmp -Output $Output -PackageOnly:$Only -ZipAfterSmoke:$Tested }
    catch { $Failure = $_.Exception.Message }
    if ($Expected) {
        if (-not $Failure.Contains($Expected)) { throw "For $Fault expected $Expected but saw '$Failure'." }
    } elseif ($Failure) { throw $Failure }
    if (-not $Expected -and (($Only -and $Runs.Count -ne 0) -or
        (-not $Only -and ($Runs.Count -ne 2 -or -not $Runs[0] -or $Runs[1])))) {
        throw 'Expected the story and chapter clients in separate processes'
    }
    if ($Expected -match '^(Invalid Win64 executable header|Empty \.|Missing \.)' -and $Runs.Count) {
        throw "Attempted a launch with invalid package data ($Fault)"
    }
    $Files = @(if (Test-Path -LiteralPath $Output) { Get-ChildItem -LiteralPath $Output -Recurse -File -Filter '*.zip' })
    if ($Fault -or $Expected -or (-not $Only -and -not $Tested)) {
        if ($Files.Count) { throw 'Unexpected published ZIP.' }
        if (Test-Path -LiteralPath $Output) {
            $Left = @(Get-ChildItem -LiteralPath $Output -Recurse -File |
                Where-Object { $_.Name -eq 'package.json' -or $_.Name -like '*.zip.partial' })
            if ($Left.Count) { throw 'Unexpected package metadata or draft.' }
        }
        return
    }
    if ($Files.Count -ne 1) { throw 'Expected one completed ZIP.' }
    foreach ($Leaf in $ExpectedLaunchers) {
        $Staged = Join-Path $Files[0].DirectoryName "Windows/$Leaf"
        if ((Get-FileHash -LiteralPath $Staged).Hash -ne (Get-FileHash -LiteralPath (Join-Path $Source $Leaf)).Hash) {
            throw "Wrong launcher staged for $Leaf"
        }
    }
    $File = $Files[0]
    $Metadata = Get-Content -Raw -LiteralPath (Join-Path $File.DirectoryName 'package.json') | ConvertFrom-Json
    if ($Metadata.runtimeSmokePassed -ne $Tested -or $Metadata.within50GB -ne $true) {
        throw 'Invalid smoke or disk budget report.'
    }
    $Zip = [IO.Compression.ZipFile]::OpenRead($File.FullName)
    try {
        if ($Zip.Entries.Count -ne 18 -or -not $Zip.GetEntry('Windows/Engine/Binaries/runtime.dll') -or
            -not $Zip.GetEntry('Windows/bootstrap.dll') -or -not $Zip.GetEntry('Windows/Posadka35/Content/Paks/second.ucas') -or
            -not $Zip.GetEntry('Windows/Posadka35/Content/Paks/game.ucas')) { throw 'Unexpected ZIP payload.' }
        foreach ($Leaf in $ExpectedLaunchers) {
            $Entry = $Zip.GetEntry("Windows/$Leaf")
            if (-not $Entry) { throw "Missing launcher in ZIP: $Leaf" }
            $Reader = $Entry.Open()
            try {
                if ((Get-FileHash -InputStream $Reader).Hash -ne (Get-FileHash -LiteralPath (Join-Path $Source $Leaf)).Hash) {
                    throw "Wrong launcher in ZIP: $Leaf"
                }
            } finally { $Reader.Dispose() }
        }
        $Size = ($Zip.Entries | Measure-Object -Property Length -Sum).Sum
        if ($Metadata.combinedBytes -ne ($Size + $File.Length) -or $Metadata.extractedBytes -ne $Size -or
            $Metadata.downloadBytes -ne $File.Length -or $Metadata.sha256 -ne (Get-FileHash -LiteralPath $File.FullName).Hash) {
            throw 'Invalid sizes or checksum.'
        }
    } finally { $Zip.Dispose() }
}
function Test-PosadkaZip64 {
    # Opt-in: may require 4 GiB of temporary disk on non-sparse filesystems.
    # Only compressed zeros and the trailer sit in the memory stream.
    $Name = 'Windows/Posadka35/Content/Paks/large.ucas'
    $Path = Join-Path $Tmp 'large.ucas'
    $Trailer = [Text.Encoding]::ASCII.GetBytes('P35 end of chunk.')
    $File = [IO.File]::Open($Path, [IO.FileMode]::CreateNew)
    try {
        $File.Position = 4294967296L
        $File.Write($Trailer, 0, $Trailer.Length)
    } finally { $File.Dispose() }
    $Length = 4294967296L + $Trailer.Length
    $Item = [pscustomobject]@{ Name = $Name; Path = $Path; Bytes = $Length; Hash = (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash }
    $Expected = @{}
    $Expected.Add($Name, $Item)
    $Buffer = [IO.MemoryStream]::new()
    try {
        $Size = & (Join-Path $Tmp 'Write-PosadkaArchive.ps1') -Destination $Buffer -Payload @($Item) -Expected $Expected
        if ($Size -ne $Length) { throw "ZIP64 size mismatch: $Size vs $Length" }
        Write-Host "ZIP64 roundtrip: $Size bytes, $($Buffer.Length) compressed, SHA256 $($Item.Hash)"
    } finally { $Buffer.Dispose() }

    # A long entry can compress into a small ZIP. Separately force both the
    # local header offset and the central directory past the 32-bit limit.
    # Reuse the zero-filled test file as a prefix, without a second 4 GiB file.
    $Name = 'Windows/Play-Chapters.cmd'
    $Launcher = Join-Path $Tmp 'Play-Chapters.cmd'
    $Item = [pscustomobject]@{
        Name = $Name
        Path = $Launcher
        Bytes = (Get-Item -LiteralPath $Launcher).Length
        Hash = (Get-FileHash -LiteralPath $Launcher -Algorithm SHA256).Hash
    }
    $Expected = @{}
    $Expected.Add($Name, $Item)
    $File = [IO.File]::Open($Path, [IO.FileMode]::Open, [IO.FileAccess]::ReadWrite)
    try {
        $File.SetLength(4294967296L)
        $File.Position = $File.Length
        $Size = & (Join-Path $Tmp 'Write-PosadkaArchive.ps1') -Destination $File -Payload @($Item) -Expected $Expected
        if ($Size -ne $Item.Bytes -or $File.Length -le 4294967296L) { throw 'ZIP64 offset test failed' }
        Write-Host "ZIP64 offset: entry at 4294967296, total $($File.Length) bytes"
    } finally { $File.Dispose() }
}

try {
    [void][IO.Directory]::CreateDirectory((Join-Path $Tmp 'Saved/Logs'))
    # Run only the early checks, without consulting a real engine on the host.
    $PreviousRoot = $env:UE_ROOT
    $PreviousPrograms = $env:ProgramFiles
    try {
        $env:UE_ROOT = $null
        $env:ProgramFiles = $null
        $Reason = ''
        try { & $Build -ZipAfterSmoke } catch { $Reason = $_.Exception.Message }
        if ($Reason -notlike '*Windows build host*Unreal Engine 5.6*') { throw "Unexpected host diagnostic: $Reason" }
        $env:ProgramFiles = $Tmp
        $Reason = ''
        try { & $Build -ZipAfterSmoke } catch { $Reason = $_.Exception.Message }
        if ($Reason -notlike 'Missing file:*UE_5.6*Fixture.ps1*UE_ROOT*') { throw "Unexpected root diagnostic: $Reason" }
    } finally {
        $env:UE_ROOT = $PreviousRoot
        $env:ProgramFiles = $PreviousPrograms
    }
    if ($Zip64) { Test-PosadkaZip64 }
    Test-Package $true
    Test-Package $false
    Test-Package $false launch 'smoke test failed'
    Test-Package $true import 'Fixture import failed'
    Test-Package $true uat 'BuildCookRun failed'
    Test-Package $true 'Posadka35.exe' 'Missing executable'
    foreach ($Target in 'bootstrap','game') {
        foreach ($Problem in 'text','short','offset','sig','arm64','dll','object','pe32', 'sections','empty','optional',
            'truncated','noPayload','missingEntry','dataEntry','virtualEntry','entryPadding','entryPastRaw',
            'nonExecutable','headerEntry','entryAtImageEnd','entryOutside','sectionInHeader','lateOffset','lateLength','shortHeader','headerPastEnd') {
            Test-Package $false "$Target/$Problem" 'Invalid Win64 executable header' $true
        }
    }
    Test-Package $true 'bootstrap/truncated' 'Invalid Win64 executable header'
    Test-Package $true 'game/noPayload' 'Invalid Win64 executable header'
    Test-Package $true 'bootstrap/arm64' 'Invalid Win64 executable header'
    Test-Package $false 'game/dll' 'Invalid Win64 executable header'
    foreach ($Ext in '.ucas','.utoc','.pak') {
        Test-Package $true "missing/$Ext" "Missing $Ext"
        Test-Package $true $Ext "Empty $Ext"
        Test-Package $true "game$Ext" "Empty $Ext"
        Test-Package $false "second$Ext" "Empty $Ext" $true
    }
    Test-Package $true 'PrereqSetup_x64.exe' 'Missing Win64 prerequisites'
    Test-Package $false '' '' $true
    Test-Package $true '' 'Choose either' $true
    Test-Package $false launch 'smoke test failed' $true
    Test-Package $false silent 'smoke test failed' $true
    Test-Package $false pair 'smoke test failed' $true
    Test-Package $false pairOnly 'smoke test failed' $true
    Test-Package $false music 'smoke test failed' $true
    foreach ($Issue in 'voices','carry','shortBank','prefix','chapterLaunch','chapterSilent','chapterMissing','chapterWrongPage','chapterConflict','garageMissing','garageWrongPage','garageNoBell',
        'studioMissing','studioNoHold','studioShort','studioWrongPage',
        'advanceMissing','advanceNoSlip','advanceShort','advanceWrongPage',
        'courtesyMissing','courtesyNoHand','courtesyShort','courtesyWrongPage',
        'suiteMissing','suiteOneKnock','suiteShort','suiteWrongPage',
        'apronMissing','apronLate','apronNoCall','apronShort','apronWrongPage',
        'lotMissing','lotLate','lotNoVika','lotShort','lotWrongPage') {
        Test-Package $false $Issue 'smoke test failed' $true
    }
    Test-Package $false conflict 'smoke test failed' $true
    foreach ($Issue in 'lostChunk','addedChunk','shortClient') {
        Test-Package $false $Issue 'Staged payload changed' $true
    }
    foreach ($Entry in ($ExpectedLaunchers + @('Posadka35.exe','Posadka35/Binaries/Win64/Posadka35.exe','Engine/Binaries/runtime.dll',
        'Posadka35/Content/Paks/second.ucas','Posadka35/Content/Paks/game.utoc','Posadka35/Content/Paks/game.pak',
        'Engine/Extras/Redist/en-us/UEPrereqSetup_x64.exe','bootstrap.dll'))) {
        Test-Package $false "flip/$Entry" "ZIP content changed: Windows/$Entry" $true
    }
    Write-Host "Win64 fixture passed: $($Counts.Ready) package modes, $($Counts.Rejected) failure paths and 2 host diagnostics."
} finally {
    # Only our newly generated synthetic fixture.
    [IO.Directory]::Delete($Tmp, $true)
}
