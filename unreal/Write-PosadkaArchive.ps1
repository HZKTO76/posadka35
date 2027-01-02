# The file build and the large-file test use the same streaming writer and
# readback. The caller owns the destination. Never load a whole UCAS into RAM.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][IO.Stream]$Destination,
    [Parameter(Mandatory)][object[]]$Payload,
    [Parameter(Mandatory)][hashtable]$Expected
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$Expected = $Expected.Clone()
$Zip = [IO.Compression.ZipArchive]::new($Destination, [IO.Compression.ZipArchiveMode]::Create, $true)
try {
    foreach ($Item in $Payload) {
        [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
            $Zip, $Item.Path, $Item.Name, [IO.Compression.CompressionLevel]::Fastest)
    }
} finally { $Zip.Dispose() }
$Destination.Position = 0
$Check = [IO.Compression.ZipArchive]::new($Destination, [IO.Compression.ZipArchiveMode]::Read, $true)
try {
    $ExtractedBytes = [long]0
    foreach ($Entry in $Check.Entries) {
        $Prior = $Expected[$Entry.FullName]
        if (-not $Prior -or $Prior.Name -cne $Entry.FullName -or $Prior.Bytes -ne $Entry.Length) {
            throw "ZIP payload mismatch: $($Entry.FullName)"
        }
        $Stream = $Entry.Open()
        try { $Digest = (Get-FileHash -InputStream $Stream -Algorithm SHA256).Hash }
        finally { $Stream.Dispose() }
        if ($Digest -ne $Prior.Hash) { throw "ZIP content changed: $($Entry.FullName)" }
        $ExtractedBytes += $Entry.Length
        $Expected.Remove($Entry.FullName)
    }
    if ($Expected.Count) { throw "Missing ZIP entries: $($Expected.Keys -join ', ')" }
} finally { $Check.Dispose() }
return $ExtractedBytes
