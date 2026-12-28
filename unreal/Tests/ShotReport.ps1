# Offline test for ../ShotReport.ps1. Synthetic images and timings stay in a private temp folder.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$Report = Join-Path (Split-Path -Parent $PSScriptRoot) 'ShotReport.ps1'
$Names = '01_sovetskaya','02_yard','03_crossing','04_downpour','05_forest','06_garage',
         '07_threequarter','08_headlamp','09_interior','10_tsarev','11_facade','12_overview'

function Get-PngWord([uint32]$Value) {
    $Bytes = [BitConverter]::GetBytes($Value)
    if ([BitConverter]::IsLittleEndian) { [array]::Reverse($Bytes) }
    $Bytes
}
function New-PngChunk([string]$Kind, [byte[]]$Data) {
    $Body = [Text.Encoding]::ASCII.GetBytes($Kind) + $Data
    $Crc = 0xffffffffL
    foreach ($Byte in $Body) {
        $Crc = $Crc -bxor $Byte
        for ($Bit=0; $Bit -lt 8; ++$Bit) {
            if ($Crc -band 1) { $Crc = ($Crc -shr 1) -bxor 0xedb88320L }
            else { $Crc = $Crc -shr 1 }
        }
    }
    (Get-PngWord $Data.Length) + $Body + (Get-PngWord ($Crc -bxor 0xffffffffL))
}
# One-bit indexed PNG. All rows use filter 0 and palette index 0. Only the palette varies.
$Header = @(137,80,78,71,13,10,26,10) + (New-PngChunk IHDR @(0,0,10,0,0,0,5,160,1,3,0,0,0))
$Raw = [byte[]]::new((1 + 2560/8) * 1440)
$Buffer = [IO.MemoryStream]::new()
try {
    $Zip = [IO.Compression.DeflateStream]::new($Buffer, [IO.Compression.CompressionMode]::Compress, $true)
    try { $Zip.Write($Raw, 0, $Raw.Length) } finally { $Zip.Dispose() }
    # zlib header and Adler-32 of N zero bytes.
    $Pixels = New-PngChunk IDAT (@(120,156) + $Buffer.ToArray() + (Get-PngWord ((($Raw.Length % 65521) -shl 16) + 1)))
} finally { $Buffer.Dispose() }
$Trailer = New-PngChunk IEND @()

function Assert-Rejected($File, $BadData, $Reason, [switch]$Compare) {
    $Path = Join-Path $Run $File
    $Original = [IO.File]::ReadAllBytes($Path)
    try {
        if ($BadData -is [string]) { $BadData = [Text.Encoding]::ASCII.GetBytes($BadData) }
        [IO.File]::WriteAllBytes($Path, $BadData)
        $Options = @{ Run=$Run; WarningAction='SilentlyContinue' }
        if ($Compare) { $Options.Baseline = $Before }
        try { $null = & $Report @Options }
        catch { if ($_.Exception.Message.StartsWith($Reason)) { return }; throw }
        throw "Expected rejection for $File ($Reason)"
    } finally { [IO.File]::WriteAllBytes($Path, $Original) }
}

$Run = Join-Path ([IO.Path]::GetTempPath()) ("P35 test " + [guid]::NewGuid().ToString('N'))
$Before = Join-Path $Run 'Before'
[void][IO.Directory]::CreateDirectory($Before)
try {
    $Cameras = "shot,eye_x,eye_y,eye_z,pitch,yaw,roll,hfov,hour,wet,rain,width,height`n"
    $Samples = "shot,sample,wall_ms,game_ms,render_ms,rhi_ms,gpu_ms`n"
    for ($I=0; $I -lt $Names.Count; ++$I) {
        $Name = $Names[$I]
        $Palette = New-PngChunk PLTE @(($I*20),40,80)
        [IO.File]::WriteAllBytes((Join-Path $Run "$Name.png"), ($Header + $Palette + $Pixels + $Trailer))
        $X = if ($I -eq 3) { 2 } else { $I }
        $Sky = if ($I -eq 2) { '20.66667,0,0' } elseif ($I -eq 3) { '0.5,1,1' } else { '13,0,0' }
        $Cameras += "$Name,$X,1,2,-10,0,0,60,$Sky,2560,1440`n"
        for ($J=1; $J -le 120; ++$J) {
            $N = 121 - $J
            $Game = if ($I -eq 1) { 0 } else { 4 }
            $Gpu = if ($I -eq 2 -or ($I -eq 3 -and $N -le 20)) { 0 } else { 2*$N }
            $Samples += "$Name,$J,$N.250,$Game,$N,80,$Gpu`n"
        }
    }
    foreach ($Dir in $Run,$Before) { [IO.File]::WriteAllText((Join-Path $Dir 'cameras.csv'), $Cameras) }
    [IO.File]::WriteAllText((Join-Path $Run 'samples.csv'), $Samples)
    $Rows = @(& $Report -Run $Run -Baseline $Before -WarningAction SilentlyContinue)
    $Saved = @(Import-Csv -LiteralPath (Join-Path $Run 'timings.csv'))
    if ($Rows.Count -ne 12 -or ($Saved.shot -join ',') -cne ($Names -join ',')) { throw 'Wrong shot order or count' }
    $First = $Saved[0]
    if ($First.frame_p50_ms -ne '60.250' -or $First.frame_p95_ms -ne '114.250' -or
        $First.cpu_p50_ms -ne '80.000' -or $First.cpu_p95_ms -ne '114.000' -or
        $First.gpu_p50_ms -ne '120.000' -or $First.gpu_p95_ms -ne '228.000') { throw 'Wrong percentiles' }
    if ($Saved[1].cpu_samples -ne '0' -or $Saved[1].cpu_p50_ms -ne 'NA' -or
        $Saved[2].gpu_samples -ne '0' -or $Saved[2].gpu_p95_ms -ne 'NA') { throw 'Missing counters counted as zero' }
    if ($Saved[3].gpu_samples -ne '100' -or $Saved[3].gpu_p50_ms -ne '140.000') { throw 'Wrong partial GPU sample' }

    $Png = [IO.File]::ReadAllBytes((Join-Path $Run '01_sovetskaya.png'))
    $NoPixels = $Header + $Palette + (New-PngChunk tEXt @(75,0,86)) + $Trailer
    Assert-Rejected '02_yard.png' $Png 'Duplicate frames'
    Assert-Rejected '01_sovetskaya.png' $Png[0..32] 'Invalid, incomplete'
    Assert-Rejected '01_sovetskaya.png' $NoPixels 'Missing PNG image data'
    Assert-Rejected 'samples.csv' $Samples.Substring(0,$Samples.LastIndexOf('12_overview,120,')) 'Expected 12 views'
    Assert-Rejected 'samples.csv' $Samples.Replace('01_sovetskaya,1,','01_sovetskaya,1.1,') 'Unexpected sample'
    Assert-Rejected 'samples.csv' $Samples.Replace(',120.250,',',-1,') 'Invalid timer'
    Assert-Rejected 'cameras.csv' $Cameras.Replace('0.5,1,1,','0.5,0,0,') 'Check FOV'
    Assert-Rejected 'cameras.csv' $Cameras.Replace('04_downpour,2,','04_downpour,3,') 'Crossing camera moved'
    Assert-Rejected 'cameras.csv' $Cameras.Replace('02_yard,1,','02_yard,2,') 'Different pose' -Compare
    Write-Host 'ShotReport passed with 12 synthetic views, 1440 samples, percentiles, NA and 9 rejection cases.'
} finally { [IO.Directory]::Delete($Run, $true) }
