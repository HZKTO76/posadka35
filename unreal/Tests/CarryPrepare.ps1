# Run against a completed --carry bake. Mutate only disposable copies.
[CmdletBinding()]
param([string]$InputData = (Join-Path $PSScriptRoot '../Content/PosadkaData'))
$ErrorActionPreference = 'Stop'
$Check = Join-Path $PSScriptRoot '../PrepareCarry.ps1'
$Stage = Join-Path ([IO.Path]::GetTempPath()) ('Carry test ' + [guid]::NewGuid().ToString('N'))
$Pose = Join-Path $Stage 'runtime/kasper_carry.pose'
function Assert-Rejected([string]$Scenario) {
    try { & $Check -Data $Stage -CheckOnly }
    catch {
        if ($_.Exception.Message -ne 'Invalid kros carry data') { throw }
        Write-Host "Rejected $Scenario"
        return
    }
    throw "Accepted $Scenario"
}

[void][IO.Directory]::CreateDirectory($Stage)
try {
    foreach ($Dir in 'runtime','kasper/melange') {
        [void][IO.Directory]::CreateDirectory((Join-Path $Stage $Dir))
    }
    foreach ($Name in 'kasper.rig','kasper_melange.rig','kasper_carry.pose') {
        Copy-Item -LiteralPath (Join-Path $InputData "runtime/$Name") -Destination (Join-Path $Stage 'runtime')
    }
    foreach ($Map in 'body','body_n','face','face_n','face_r','melange/body') {
        $Path = "kasper/$Map.png"
        Copy-Item -LiteralPath (Join-Path $InputData $Path) -Destination (Join-Path $Stage $Path)
    }
    Assert-Rejected 'missing jersey normal'
    Copy-Item -LiteralPath (Join-Path $InputData 'kasper/melange/body_n.png') -Destination (Join-Path $Stage 'kasper/melange')
    & $Check -Data $Stage -CheckOnly
    $Bytes = [IO.File]::ReadAllBytes($Pose)
    $Bytes[3] = 83
    [IO.File]::WriteAllBytes($Pose,$Bytes)
    Assert-Rejected 'sitting pose'
    $Bytes[3] = 67
    $Bytes[8] = $Bytes[8] -bxor 1
    [IO.File]::WriteAllBytes($Pose,$Bytes)
    Assert-Rejected 'wrong vertex count'
    Write-Host 'Kros preflight OK'
} finally {
    [IO.Directory]::Delete($Stage,$true)
}
