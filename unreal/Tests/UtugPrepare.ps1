# Offline against a local PosadkaData set. Only the staged copy is modified.
[CmdletBinding()]
param([string]$InputData = (Join-Path $PSScriptRoot '../Content/PosadkaData'))
$ErrorActionPreference = 'Stop'
$Prepare = Join-Path $PSScriptRoot '../PrepareUtug.ps1'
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
    $Original = (Get-FileHash -LiteralPath $Hero).Hash
    $Witness = [IO.File]::ReadAllBytes($Rig)
    & $Prepare -Data $Stage -CheckOnly
    # Complete pre-receipt data must work even without a Python installation.
    $SavedPath = $env:PATH
    try {
        $env:PATH = ''
        & $Prepare -Data $Stage
    } finally { $env:PATH = $SavedPath }
    if (Test-Path -LiteralPath $Receipt) { throw 'Valid legacy set was rewritten' }
    Copy-Item -LiteralPath (Join-Path $Stage 'hero/face.png') -Destination $Face
    Assert-Rejected 'copied legacy face map'
    Copy-Item -LiteralPath (Join-Path $InputData 'utug/face.png') -Destination $Face
    [IO.File]::WriteAllBytes($Rig, $Witness[0..22])
    Assert-Rejected 'truncated P35H'
    $Wrong = $Witness.Clone()
    $HeroBytes = [IO.File]::ReadAllBytes($Hero)
    # The face section follows the suit, whose size differs between the two rigs.
    $SourceNose = 48 + 60*15519 + 4*78561 + 12 + 60*893
    $TargetNose = 48 + 60*16782 + 4*86439 + 12 + 60*893
    [Array]::Copy($HeroBytes,$SourceNose,$Wrong,$TargetNose,12)
    [IO.File]::WriteAllBytes($Rig,$Wrong)
    Assert-Rejected 'foreign nose on correct body'
    [IO.File]::WriteAllBytes($Rig,$HeroBytes)
    Assert-Rejected 'Tsarev under the witness file name'
    & $Prepare -Data $Stage | Out-Null
    & $Prepare -Data $Stage -CheckOnly
    if (-not (Test-Path -LiteralPath $Receipt) -or (Get-FileHash -LiteralPath $Hero).Hash -ne $Original) {
        throw 'Missing receipt or changed Tsarev'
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
    Write-Host 'PASS kros/utug offline reuse, six rejections, repair and Tsarev preservation'
} finally {
    [IO.Directory]::Delete($Stage,$true)
}
