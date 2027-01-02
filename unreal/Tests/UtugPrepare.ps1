# Offline against a local PosadkaData set. Only the staged copy is modified.
[CmdletBinding()]
param([string]$InputData = (Join-Path $PSScriptRoot '../Content/PosadkaData'))
$ErrorActionPreference = 'Stop'
$Prepare = Join-Path $PSScriptRoot '../PrepareUtug.ps1'
$Baker = Join-Path $PSScriptRoot '../Content/Python/Utug/UtugBake.py'
$Stage = Join-Path ([IO.Path]::GetTempPath()) ('Utug test ' + [guid]::NewGuid().ToString('N'))
$Rig = Join-Path $Stage 'runtime/utug.rig'
$Hero = Join-Path $Stage 'runtime/hero.rig'
$Face = Join-Path $Stage 'utug/face.png'
$Receipt = Join-Path $Stage 'utug/kros.json'

function Assert-Rejected([string]$Reason) {
    try { & $Prepare -Data $Stage -CheckOnly }
    catch {
        if ($_.Exception.Message -ne 'Invalid kros/utug data') { throw }
        Write-Host "Rejected $Reason"
        return
    }
    throw "Accepted $Reason"
}

[void][IO.Directory]::CreateDirectory($Stage)
try {
    foreach ($Part in 'runtime','utug','hero') {
        [void][IO.Directory]::CreateDirectory((Join-Path $Stage $Part))
    }
    foreach ($Part in 'utug','hero') {
        foreach ($Map in 'body','body_n','face','face_n','face_r') {
            Copy-Item -LiteralPath (Join-Path $InputData "$Part/$Map.png") -Destination (Join-Path $Stage $Part)
        }
    }
    foreach ($Name in 'hero','utug') {
        Copy-Item -LiteralPath (Join-Path $InputData "runtime/$Name.rig") -Destination (Join-Path $Stage 'runtime')
    }
    $HeroFiles = @($Hero) + @(Get-ChildItem -LiteralPath (Join-Path $Stage 'hero') -File | ForEach-Object FullName)
    $Original = (Get-FileHash -LiteralPath $HeroFiles).Hash
    Assert-Rejected 'unversioned files without receipt'
    $Legacy = [ordered]@{character = 'kros/utug'; output = @{}}
    foreach ($Name in 'runtime/utug.rig','utug/body.png','utug/body_n.png','utug/face.png','utug/face_n.png','utug/face_r.png') {
        $Legacy.output[$Name] = (Get-FileHash -LiteralPath (Join-Path $Stage $Name)).Hash
    }
    [IO.File]::WriteAllText($Receipt,($Legacy | ConvertTo-Json))
    Assert-Rejected 'legacy receipt with matching output hashes'
    # All six hashes can match the previous portrait 2 mesh exactly.
    $Legacy.portrait = 2
    [IO.File]::WriteAllText($Receipt,($Legacy | ConvertTo-Json))
    Assert-Rejected 'portrait 2 without a baker hash'
    $Legacy.baker = '0' * 64
    [IO.File]::WriteAllText($Receipt,($Legacy | ConvertTo-Json))
    Assert-Rejected 'portrait 2 from an older baker'
    $SavedPath = $env:PATH
    try {
        $env:PATH = ''
        try {
            & $Prepare -Data $Stage
            throw 'Silently accepted a stale baker without Python'
        } catch {
            if ($_.Exception.Message -notlike 'UtugBake.py requires Python*') { throw }
        }
    } finally { $env:PATH = $SavedPath }
    & $Prepare -Data $Stage | Out-Null
    & $Prepare -Data $Stage -CheckOnly
    $Current = Get-Content -LiteralPath $Receipt -Raw
    $Bake = $Current | ConvertFrom-Json
    if ($Bake.portrait -ne 2) { throw 'Automatic portrait upgrade failed' }
    if ($Bake.baker -ne (Get-FileHash -LiteralPath $Baker -Algorithm SHA256).Hash) {
        throw 'Missing or stale baker hash after upgrade'
    }
    $Witness = [IO.File]::ReadAllBytes($Rig)
    # The current receipt and all six files must work without Python.
    $SavedPath = $env:PATH
    try {
        $env:PATH = ''
        & $Prepare -Data $Stage
    } finally { $env:PATH = $SavedPath }
    $Bake.tailor = '0' * 64
    [IO.File]::WriteAllText($Receipt,($Bake | ConvertTo-Json))
    Assert-Rejected 'older trouser pattern'
    $Bake = $Current | ConvertFrom-Json
    $Bake.baker = @($Bake.baker)
    [IO.File]::WriteAllText($Receipt,($Bake | ConvertTo-Json))
    Assert-Rejected 'non-string baker hash'
    $Bake = $Current | ConvertFrom-Json
    foreach ($Revision in 1, '2', 3) {
        $Bake.portrait = $Revision
        [IO.File]::WriteAllText($Receipt,($Bake | ConvertTo-Json))
        Assert-Rejected "unexpected portrait $Revision ($($Revision.GetType().Name))"
    }
    $Bake = $Current | ConvertFrom-Json
    $Bake.character = 'hero'
    [IO.File]::WriteAllText($Receipt,($Bake | ConvertTo-Json))
    Assert-Rejected 'another character in the receipt'
    $Bake = $Current | ConvertFrom-Json
    $Correct = [IO.File]::ReadAllBytes($Face)
    Copy-Item -LiteralPath (Join-Path $Stage 'hero/face.png') -Destination $Face
    $Bake.output.'utug/face.png' = (Get-FileHash -LiteralPath $Face).Hash
    [IO.File]::WriteAllText($Receipt,($Bake | ConvertTo-Json))
    Assert-Rejected 'Tsarev face map with matching hash'
    [IO.File]::WriteAllBytes($Face,$Correct)
    [IO.File]::WriteAllText($Receipt,$Current)
    [IO.File]::WriteAllBytes($Rig, $Witness[0..22])
    Assert-Rejected 'truncated P35H'
    $Wrong = $Witness.Clone()
    $HeroBytes = [IO.File]::ReadAllBytes($Hero)
    # The face section follows the suit, whose size differs between the two rigs.
    $SourceNose = 48 + 60*15519 + 4*78561 + 12 + 60*893
    $TargetNose = 48 + 60*16782 + 4*86439 + 12 + 60*893
    [Array]::Copy($HeroBytes,$SourceNose,$Wrong,$TargetNose,12)
    [IO.File]::WriteAllBytes($Rig,$Wrong)
    $Bake = $Current | ConvertFrom-Json
    $Bake.output.'runtime/utug.rig' = (Get-FileHash -LiteralPath $Rig).Hash
    [IO.File]::WriteAllText($Receipt,($Bake | ConvertTo-Json))
    Assert-Rejected 'foreign nose on correct body with matching hash'
    [IO.File]::WriteAllBytes($Rig,$HeroBytes)
    Assert-Rejected 'Tsarev under the witness file name'
    & $Prepare -Data $Stage | Out-Null
    & $Prepare -Data $Stage -CheckOnly
    if (Compare-Object $Original (Get-FileHash -LiteralPath $HeroFiles).Hash) {
        throw 'Changed Tsarev data'
    }
    $Correct = [IO.File]::ReadAllBytes($Face)
    $Damaged = $Correct.Clone()
    $Damaged[400] = $Damaged[400] -bxor 1
    [IO.File]::WriteAllBytes($Face,$Damaged)
    Assert-Rejected 'one changed byte in the face map'
    [IO.File]::WriteAllBytes($Face,$Correct)
    & $Prepare -Data $Stage -CheckOnly
    [IO.File]::WriteAllText($Receipt,'{')
    Assert-Rejected 'broken receipt'
    Write-Host 'PASS kros/utug portrait upgrade, offline reuse, repair and Tsarev preservation'
} finally {
    [IO.Directory]::Delete($Stage,$true)
}
