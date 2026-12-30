# Six optional P35W body sections and matching material inputs. Offline reuse is supported.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Data, [switch]$CheckOnly)
$ErrorActionPreference = 'Stop'
$Data = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Data)
function Test-PosadkaWardrobe {
    $Receipt = Join-Path $Data 'wardrobe/receipt.json'
    if (-not (Test-Path -LiteralPath $Receipt -PathType Leaf)) { return $false }
    try { $Bake = Get-Content -LiteralPath $Receipt -Raw | ConvertFrom-Json }
    catch { return $false }
    if ($Bake.version -ne 1) { return $false }
    foreach ($Key in 'WardrobeBake.py','TsarevClothes.py','UtugClothes.py') {
        $Path = Join-Path $PSScriptRoot "Content/Python/Wardrobe/$Key"
        if ((Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ne $Bake.inputs.$Key) { return $false }
    }
    foreach ($Role in 'hero','utug') {
        foreach ($Key in "runtime/$Role.rig","$Role/body.png","$Role/body_n.png") {
            $Path = Join-Path $Data $Key
            if ((Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ne $Bake.inputs.$Key) { return $false }
        }
        foreach ($Slot in 1..3) {
            $Id = "${Role}_$Slot"
            foreach ($Key in "runtime/wardrobe/$Id.wear","wardrobe/$Id/body.png","wardrobe/$Id/body_n.png") {
                $Path = Join-Path $Data $Key
                if (-not (Test-Path -LiteralPath $Path -PathType Leaf) -or
                    (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ne $Bake.files.$Key) { return $false }
            }
        }
    }
    return $true
}
if (Test-PosadkaWardrobe) { return $true }
if ($CheckOnly) { throw 'Missing or invalid P35W wardrobe' }
$Script = Join-Path $PSScriptRoot 'Content/Python/Wardrobe/WardrobeBake.py'
foreach ($Launcher in 'python','py','python3') {
    $Python = Get-Command $Launcher -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $Python) { continue }
    $Options = @()
    if ($Launcher -eq 'py') { $Options = @('-3') }
    & $Python.Source @Options -c 'import sys, numpy; from PIL.Image import Resampling; sys.exit(sys.version_info < (3,10))'
    if ($LASTEXITCODE -ne 0) { continue }
    & $Python.Source @Options $Script --data $Data | Out-Host
    if ($LASTEXITCODE -ne 0 -or -not (Test-PosadkaWardrobe)) { throw 'WardrobeBake.py failed' }
    return $true
}
if (-not (Test-Path -LiteralPath (Join-Path $Data 'wardrobe/receipt.json'))) {
    Write-Warning 'No wardrobe bake or Python with NumPy and Pillow. Using original outfits.'
    return $false
}
throw 'WardrobeBake.py requires Python 3.10+ with NumPy and Pillow.'
