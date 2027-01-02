# Run against a completed --carry bake. Mutate only disposable copies.
[CmdletBinding()]
param([string]$InputData = (Join-Path $PSScriptRoot '../Content/PosadkaData'), [switch]$SelectorOnly)
$ErrorActionPreference = 'Stop'
$Check = Join-Path $PSScriptRoot '../PrepareCarry.ps1'
$Stage = Join-Path ([IO.Path]::GetTempPath()) ('Carry test ' + [guid]::NewGuid().ToString('N'))
$Pose = Join-Path $Stage 'runtime/kasper_carry.pose'
# Execute the real story preflight and marker check without invoking UE.
$Prepare = (Resolve-Path -LiteralPath "$PSScriptRoot/../Prepare.ps1").Path
$Tokens = $Issues = $null
$Ast = [System.Management.Automation.Language.Parser]::ParseFile($Prepare,[ref]$Tokens,[ref]$Issues)
if ($Issues) { throw ($Issues -join [Environment]::NewLine) }
$Function = $Ast.Find({
    param($Node)
    $Node -is [System.Management.Automation.Language.FunctionDefinitionAst] -and
        $Node.Name -eq 'Initialize-PosadkaCarry'
}, $true)
$Guard = $Ast.Find({
    param($Node)
    $Node -is [System.Management.Automation.Language.IfStatementAst] -and
        $Node.Extent.Text.Contains('POSADKA_KASPER_MELANGE_OK')
}, $true)
if (-not $Function -or -not $Guard) { throw 'Missing story carry checks' }
# Exercise the same mode selector that gates the bake, independently of the editor.
$Selector = $Ast.Find({
    param($Node)
    $Node -is [System.Management.Automation.Language.AssignmentStatementAst] -and
        $Node.Left.Extent.Text -eq '$CarryReady'
}, $true)
if (-not $Selector) { throw 'Missing Kasper mode selector' }
& {
    function Initialize-PosadkaCarry([string]$Root, [string]$Data, [switch]$Required) {
        if ($Required.IsPresent -ne ($KrosCarry -or $ForPackage)) { throw 'Unexpected mandatory portrait' }
        return $true
    }
    $Data = $InputData
    $Select = [scriptblock]::Create($Selector.Right.Extent.Text)
    foreach ($Mode in 'Drive','Story','Wedding','Chapters','Package') {
        $ForPackage = $Mode -eq 'Package'
        $KrosCarry = $Mode -eq 'Wedding'
        $PosadkaStory = $KrosCarry -or $Mode -eq 'Story'
        $PosadkaChapters = $Mode -eq 'Chapters'
        if ((& $Select) -ne ($Mode -ne 'Drive')) { throw "Wrong Kasper setup in $Mode" }
    }
}
if ($SelectorOnly) { Write-Host 'Kasper selector passed: Drive, Story, Wedding, Chapters, Package'; return }
. ([scriptblock]::Create($Function.Extent.Text))
$Materials = [scriptblock]::Create($Guard.Extent.Text)
$Root = Join-Path $Stage 'unreal'

function Assert-Optional([string]$Prefix) {
    $Result = @(Initialize-PosadkaCarry -Root $Root -Data $Stage 3>&1)
    if ($Result.Count -ne 2 -or $Result[0] -isnot [System.Management.Automation.WarningRecord] -or
        $Result[0].Message -notlike "$Prefix*" -or $Result[1] -ne $false) { throw "Expected warning for $Prefix" }
    try {
        Initialize-PosadkaCarry -Root $Root -Data $Stage -Required
        throw "Rehearsal accepted $Prefix"
    } catch {
        if ($_.Exception.Message -notlike "$Prefix*") { throw }
    }
    Write-Host "Story warns, rehearsal rejects ($Prefix)"
}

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
    foreach ($Dir in 'runtime','kasper/melange','unreal','ppl') {
        [void][IO.Directory]::CreateDirectory((Join-Path $Stage $Dir))
    }
    Copy-Item -LiteralPath $Check -Destination $Root
    Assert-Optional 'Missing kros source'
    foreach ($Leaf in 'kasper.json','kasper_cine.json','kasperc.webp','kaspern.webp',
                       'kasper_fc.webp','kasper_fn.webp','kasper_fr.webp','kasper_hc.webp') {
        Set-Content -LiteralPath (Join-Path $Stage "ppl/$Leaf") -Value 'fixture'
    }
    $SavedPath = $env:PATH
    try {
        $env:PATH = ''
        Assert-Optional 'KasperBake.py requires Python'
    } finally { $env:PATH = $SavedPath }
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
    try {
        $env:PATH = ''
        foreach ($Strict in $false,$true) {
            if (-not (Initialize-PosadkaCarry -Root $Root -Data $Stage -Required:$Strict)) {
                throw 'Complete pair rejected offline'
            }
        }
    } finally { $env:PATH = $SavedPath }
    $Bytes = [IO.File]::ReadAllBytes($Pose)
    $Bytes[3] = 83
    [IO.File]::WriteAllBytes($Pose,$Bytes)
    Assert-Rejected 'sitting pose'
    $Bytes[3] = 67
    $Bytes[8] = $Bytes[8] -bxor 1
    [IO.File]::WriteAllBytes($Pose,$Bytes)
    Assert-Rejected 'wrong vertex count'
    try {
        Initialize-PosadkaCarry -Root $Root -Data $Stage
        throw 'Story swallowed damaged pose'
    } catch {
        if ($_.Exception.Message -ne 'Invalid kros carry data') { throw }
    }
    $Name = 'materials'
    $Log = Join-Path $Stage 'test.log'
    $Base = 'POSADKA_KASPER_OK materials=5 textures=5'
    $Jersey = 'POSADKA_KASPER_MELANGE_OK materials=1 textures=2'
    $CarryReady = $true
    Set-Content -LiteralPath $Log -Value @($Base,$Jersey)
    & $Materials
    foreach ($Bad in $Base,$Jersey,($Base + [Environment]::NewLine + $Jersey + '0')) {
        Set-Content -LiteralPath $Log -Value $Bad
        try {
            & $Materials
            throw 'Accepted incomplete character materials'
        } catch {
            if ($_.Exception.Message -notlike 'Missing Kasper wedding materials.*') { throw }
        }
    }
    $CarryReady = $false
    & $Materials
    Write-Host 'Kros preflight OK'
} finally {
    [IO.Directory]::Delete($Stage,$true)
}
