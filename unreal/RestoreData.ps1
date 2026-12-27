# Restore the source library for PosadkaBake without touching a local export.
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$Package = Join-Path $PSScriptRoot 'SourceData'
$Manifest = Join-Path $Package 'library.json'
$Content = Join-Path $PSScriptRoot 'Content'
$Data = Join-Path $Content 'PosadkaData'
$Stamp = '.source-library'
$Revision = (Get-FileHash -LiteralPath $Manifest -Algorithm SHA256).Hash
if (Test-Path -LiteralPath $Data) {
    $Installed = Join-Path $Data $Stamp
    if ((Test-Path -LiteralPath $Installed) -and
        (Get-Content -LiteralPath $Installed -Raw).Trim() -ne $Revision) {
        throw "SourceData changed. Move your existing $Data to a backup location, then run RestoreData.ps1 again."
    }
    Write-Host 'Keeping existing PosadkaData.'
    return
}

Add-Type -AssemblyName System.IO.Compression.FileSystem
$Library = Get-Content -LiteralPath $Manifest -Raw | ConvertFrom-Json
$Archives = @($Library.PSObject.Properties)
if (!$Archives.Count) { throw 'Empty library.json' }
foreach ($Item in $Archives) {
    if ($Item.Name -cnotmatch '^[a-z]+-[0-9]+\.zip$') { throw "Invalid package name: $($Item.Name)" }
    $Archive = Join-Path $Package $Item.Name
    if ((Get-FileHash -LiteralPath $Archive -Algorithm SHA256).Hash -ne $Item.Value) {
        throw "Check failed: $Archive"
    }
}
$Temp = Join-Path $Content ('PosadkaData-' + [Guid]::NewGuid().ToString('N'))
[void][System.IO.Directory]::CreateDirectory($Temp)
try {
    foreach ($Item in $Archives) {
        [System.IO.Compression.ZipFile]::ExtractToDirectory((Join-Path $Package $Item.Name), $Temp)
    }
    foreach ($Key in @('runtime/world.json','materials.json','stats.json','osm.json')) {
        if (!(Test-Path -LiteralPath (Join-Path $Temp $Key) -PathType Leaf)) { throw "Missing $Key" }
    }
    [System.IO.File]::WriteAllText((Join-Path $Temp $Stamp), $Revision)
    [System.IO.Directory]::Move($Temp, $Data)
} finally {
    if ([System.IO.Directory]::Exists($Temp)) { [System.IO.Directory]::Delete($Temp, $true) }
}
Write-Host "Restored $($Archives.Count) archives to $Data."
