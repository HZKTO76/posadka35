# Validate the wedding witness before importing materials or staging runtime data.
# This script also runs standalone against a staging folder in Tests/UtugPrepare.ps1.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Data, [switch]$CheckOnly)
$ErrorActionPreference = 'Stop'
$Data = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Data)
$Script = Join-Path $PSScriptRoot 'Content/Python/Utug/UtugBake.py'
$Tailor = Join-Path $PSScriptRoot 'Content/Python/Utug/UtugTailor.py'

function Test-WitnessRig([string]$Path) {
    $File = Get-Item -LiteralPath $Path -ErrorAction SilentlyContinue
    if (-not $File -or $File.PSIsContainer -or $File.Length -gt 32MB) { return $false }
    $Reader = [IO.BinaryReader]::new([IO.File]::OpenRead($File.FullName))
    try {
        if ([Text.Encoding]::ASCII.GetString($Reader.ReadBytes(4)) -cne 'P35H' -or
            $Reader.ReadUInt32() -ne 2 -or $Reader.ReadUInt32() -ne 7) { return $false }
        # Same landmarks and tolerance as PosadkaUtug.h, in metres before animation.
        $Mid = @(0.,0.,0.)
        foreach ($Eye in @(@(.028505,1.659290,.134785),@(-.032394,1.658628,.135998))) {
            $Error2 = 0.
            for ($i=0; $i -lt 3; $i++) {
                $Value = [double]$Reader.ReadSingle()
                $Mid[$i] += .5*$Value
                $Error2 += ($Value-$Eye[$i])*($Value-$Eye[$i])
            }
            if (-not ($Error2 -le .00000025)) { return $false }
        }
        if ($Reader.ReadUInt32() -ne 16782 -or $Reader.ReadUInt32() -ne 86439 -or
            $Reader.ReadUInt32() -ne 0) { return $false }
        [void]$Reader.BaseStream.Seek(60*16782+4*86439,[IO.SeekOrigin]::Current)
        if ($Reader.ReadUInt32() -ne 18322) { return $false }
        [void]$Reader.BaseStream.Seek(8+60*893,[IO.SeekOrigin]::Current)
        $Nose = @(.001376,-.030834,.047889)
        $Error2 = 0.
        for ($i=0; $i -lt 3; $i++) {
            $Delta = [double]$Reader.ReadSingle()-$Mid[$i]-$Nose[$i]
            $Error2 += $Delta*$Delta
        }
        return ($Error2 -le .00000025)
    } catch [IO.EndOfStreamException] {
        return $false
    } finally { $Reader.Dispose() }
}

function Test-WitnessData {
    if (-not (Test-WitnessRig (Join-Path $Data 'runtime/utug.rig'))) { return $false }
    $Receipt = Join-Path $Data 'utug/kros.json'
    # Position and weight edits can keep both the portrait revision and
    # P35H landmarks intact. Match the bake script as well as its outputs.
    if (-not (Test-Path -LiteralPath $Receipt -PathType Leaf)) { return $false }
    try { $Bake = Get-Content -LiteralPath $Receipt -Raw | ConvertFrom-Json }
    catch { return $false }
    if ($Bake.character -isnot [string] -or $Bake.character -cne 'kros/utug' -or
        ($Bake.portrait -isnot [int] -and $Bake.portrait -isnot [long]) -or
        $Bake.portrait -ne 2 -or $Bake.baker -isnot [string] -or
        -not (Test-Path -LiteralPath $Script -PathType Leaf) -or
        $Bake.baker -ne (Get-FileHash -LiteralPath $Script -Algorithm SHA256).Hash -or
        $Bake.tailor -isnot [string] -or
        -not (Test-Path -LiteralPath $Tailor -PathType Leaf) -or
        $Bake.tailor -ne (Get-FileHash -LiteralPath $Tailor -Algorithm SHA256).Hash) { return $false }
    foreach ($Name in 'runtime/utug.rig','utug/body.png','utug/body_n.png','utug/face.png','utug/face_n.png','utug/face_r.png') {
        $File = Get-Item -LiteralPath (Join-Path $Data $Name) -ErrorAction SilentlyContinue
        if (-not $File -or $File.PSIsContainer -or $File.Length -eq 0) { return $false }
        $Expected = $Bake.output.$Name
        if ($Expected -isnot [string] -or $Expected -ne (Get-FileHash -LiteralPath $File.FullName -Algorithm SHA256).Hash) {
            return $false
        }
        if ($Name.StartsWith('utug/')) {
            $Hero = Join-Path $Data ($Name.Replace('utug/','hero/'))
            if ((Test-Path -LiteralPath $Hero -PathType Leaf) -and
                (Get-FileHash -LiteralPath $Hero).Hash -eq $Expected) { return $false }
        }
    }
    return $true
}

if (Test-WitnessData) { return }
if ($CheckOnly) { throw 'Invalid kros/utug data' }
if (-not (Test-Path -LiteralPath $Script -PathType Leaf)) { throw "Missing file: $Script" }
Write-Host 'Missing or stale witness data. Rebuilding Utug from kros.'
foreach ($Launcher in 'python', 'py', 'python3') {
    $Python = Get-Command $Launcher -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $Python) { continue }
    $Options = @()
    if ($Launcher -eq 'py') { $Options = @('-3') }
    & $Python.Source @Options -c "import sys, numpy; from PIL import features; sys.exit(sys.version_info < (3, 10) or not features.check('webp'))"
    if ($LASTEXITCODE -ne 0) { continue }
    & $Python.Source @Options $Script --out $Data
    if ($LASTEXITCODE -ne 0) { throw "UtugBake.py failed ($LASTEXITCODE)" }
    if (-not (Test-WitnessData)) { throw 'Invalid kros/utug data after bake' }
    return
}
throw 'UtugBake.py requires Python 3.10+ with NumPy and Pillow (WebP). Install with python -m pip install numpy Pillow.'
