# Opt-in kros rehearsal. Reuse a prepared pair even on an offline machine.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Data, [switch]$CheckOnly)
$ErrorActionPreference = 'Stop'

function Test-CarryData {
    foreach ($Name in 'kasper.rig','kasper_melange.rig','kasper_carry.pose') {
        $File = Get-Item -LiteralPath (Join-Path $Data "runtime/$Name") -ErrorAction SilentlyContinue
        if (-not $File -or $File.PSIsContainer -or $File.Length -lt 36 -or $File.Length -gt 32MB) { return $false }
        $InputFile = [IO.BinaryReader]::new([IO.File]::OpenRead($File.FullName))
        try {
            $Magic = [Text.Encoding]::ASCII.GetString($InputFile.ReadBytes(4))
            if ($Name.EndsWith('.pose')) {
                if ($Magic -cne 'P35C' -or $InputFile.ReadUInt32() -ne 1 -or
                    $File.Length -ne 20 + 40L * $InputFile.ReadUInt32()) { return $false }
            } elseif ($Magic -cne 'P35H' -or $InputFile.ReadUInt32() -ne 2 -or
                      $InputFile.ReadUInt32() -ne 7) { return $false }
        } finally { $InputFile.Dispose() }
    }
    foreach ($Map in 'body','body_n','face','face_n','face_r','melange/body','melange/body_n') {
        $File = Get-Item -LiteralPath (Join-Path $Data "kasper/$Map.png") -ErrorAction SilentlyContinue
        if (-not $File -or $File.PSIsContainer -or $File.Length -eq 0) { return $false }
    }
    return $true
}

if (Test-CarryData) { return }
if ($CheckOnly) { throw 'Invalid kros carry data' }
$Bake = Join-Path $PSScriptRoot 'Content/Python/Kasper/KasperBake.py'
$Source = Join-Path $PSScriptRoot '../ppl'
foreach ($Launcher in 'python','py','python3') {
    $Python = Get-Command $Launcher -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $Python) { continue }
    $Options = @()
    if ($Launcher -eq 'py') { $Options = @('-3') }
    & $Python.Source @Options -c "import sys,numpy; from PIL import features; sys.exit(sys.version_info < (3,10) or not features.check('webp'))"
    if ($LASTEXITCODE -ne 0) { continue }
    & $Python.Source @Options $Bake --src $Source --out $Data --carry
    if ($LASTEXITCODE -ne 0 -or -not (Test-CarryData)) { throw 'KasperBake.py --carry failed' }
    return
}
throw 'KasperBake.py requires Python 3.10+ with NumPy and Pillow (WebP).'
