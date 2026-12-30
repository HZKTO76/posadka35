# Keep the original recording intact. PosadkaData/runtime is already staged as UFS.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Data)
$ErrorActionPreference = 'Stop'
$Source = Join-Path (Split-Path -Parent $PSScriptRoot) 'audio/r/r02.mp3'
$Folder = Join-Path $Data 'runtime/music'
$Dest = Join-Path $Folder 'r02.mp3'
$Hash = '416089212c9acd553dd42c800122c198604a92ed0f9342d648e6c8188c724127'
function Test-PosadkaMaster([string]$File) {
    return (Test-Path -LiteralPath $File -PathType Leaf) -and
        ((Get-FileHash -LiteralPath $File -Algorithm SHA256).Hash -eq $Hash)
}
if (Test-PosadkaMaster $Dest) { return }
if (-not (Test-PosadkaMaster $Source)) {
    Write-Warning 'YA TSAREV unavailable. Include audio/r/r02.mp3 from this checkout for the story soundtrack.'
    return
}
[void][IO.Directory]::CreateDirectory($Folder)
Copy-Item -LiteralPath $Source -Destination $Dest
if (-not (Test-PosadkaMaster $Dest)) { throw 'Incomplete YA TSAREV recording in runtime/music' }
