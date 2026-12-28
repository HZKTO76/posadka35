# Recheck an unpacked run, or process the new run from Shots.ps1.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Run, [string]$Baseline)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$Names = @('01_sovetskaya','02_yard','03_crossing','04_downpour','05_forest','06_garage',
           '07_threequarter','08_headlamp','09_interior','10_tsarev','11_facade','12_overview')
$Culture = [Globalization.CultureInfo]::InvariantCulture
$DecodeImages = [Environment]::OSVersion.Platform -eq [PlatformID]::Win32NT
if ($DecodeImages) { Add-Type -AssemblyName System.Drawing }
function Read-PosadkaMeasurement([string]$Value) {
    if ($Value -notmatch '^-?[0-9]+(\.[0-9]+)?$') { throw "Invalid measurement: $Value" }
    $Result = [double]::Parse($Value, $Culture)
    if ([double]::IsInfinity($Result)) { throw 'Measurement out of range' }
    return $Result
}
function Get-PosadkaQuantile([double[]]$Series, [double]$Fraction) {
    if (-not $Series.Count) { return 'NA' }
    $Rank = [int][math]::Ceiling($Fraction * $Series.Count) - 1
    return $Series[$Rank].ToString('0.000', $Culture)
}
function Assert-PosadkaFrame([string]$Path) {
    # PNG signature, IHDR with 2560 x 1440 pixels, final IEND (including CRC).
    $Bytes = [IO.File]::ReadAllBytes($Path)
    if ($Bytes.Length -lt 67 -or
        [BitConverter]::ToString($Bytes,0,24) -ne '89-50-4E-47-0D-0A-1A-0A-00-00-00-0D-49-48-44-52-00-00-0A-00-00-00-05-A0' -or
        [BitConverter]::ToString($Bytes,$Bytes.Length-12,12) -ne '00-00-00-00-49-45-4E-44-AE-42-60-82') {
        throw "Invalid, incomplete or wrong-sized PNG: $Path"
    }
    # Walk from the end of IHDR to IEND. A header and trailer alone are not a frame.
    $At = 33
    $End = $Bytes.Length - 12
    $HasPixels = $false
    while ($At -lt $End) {
        if ($End - $At -lt 12) { throw "Truncated PNG chunk: $Path" }
        $Length = [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($Bytes, $At))
        if ($Length -lt 0 -or $Length -gt $End - $At - 12) { throw "Bad PNG chunk size: $Path" }
        $Kind = [Text.Encoding]::ASCII.GetString($Bytes, $At + 4, 4)
        if ($Kind -ceq 'IDAT' -and $Length -gt 0) { $HasPixels = $true }
        if ($Kind -cin 'IHDR','IEND') { throw "Unexpected PNG chunk $Kind in $Path" }
        $At += 12 + $Length
    }
    if (-not $HasPixels) { throw "Missing PNG image data: $Path" }
    if ($DecodeImages) {
        $Stream = [IO.MemoryStream]::new($Bytes, $false)
        try {
            $Decoded = [Drawing.Image]::FromStream($Stream, $false, $true)
            $Decoded.Dispose()
        } catch {
            throw "Cannot decode PNG: $Path. $($_.Exception.Message)"
        } finally {
            $Stream.Dispose()
        }
    }
}
$Run = (Resolve-Path -LiteralPath $Run).ProviderPath
$CameraFile = Join-Path $Run 'cameras.csv'
$Cameras = @(Import-Csv -LiteralPath $CameraFile)
$Data = @(Import-Csv -LiteralPath (Join-Path $Run 'samples.csv'))
if ($Cameras.Count -ne 12 -or $Data.Count -ne 1440 -or
    @(Get-ChildItem -LiteralPath $Run -File -Filter '*.png').Count -ne 12) {
    throw 'Expected 12 views, 12 PNG files and 1440 samples.'
}
if ($Baseline) {
    $Prior = Join-Path $Baseline 'cameras.csv'
    if ((Get-FileHash -LiteralPath $Prior).Hash -ne (Get-FileHash -LiteralPath $CameraFile).Hash) {
        throw 'Different pose, FOV, weather, clock, resolution or shot order. Keep both runs for diagnosis.'
    }
}
$Seen = @{}
$Rows = for ($I=0; $I -lt $Names.Count; ++$I) {
    $Name = $Names[$I]
    $File = Join-Path $Run "$Name.png"
    Assert-PosadkaFrame $File
    $Digest = (Get-FileHash -LiteralPath $File).Hash
    if ($Seen.ContainsKey($Digest)) { throw "Duplicate frames: $($Seen[$Digest]) and $Name" }
    $Seen[$Digest] = $Name
    $Camera = $Cameras[$I]
    if ($Camera.shot -cne $Name -or $Camera.width -ne '2560' -or $Camera.height -ne '1440') {
        throw "Invalid camera or resolution: $Name"
    }
    foreach ($Field in 'eye_x','eye_y','eye_z','pitch','yaw','roll','hfov','hour','wet','rain') {
        [void](Read-PosadkaMeasurement $Camera.$Field)
    }
    $Rain = [int]($Name -eq '04_downpour')
    $Hour = if ($Rain) { 0.5 } elseif ($Name -eq '03_crossing') { 20 + 40/60 } else { 13 }
    if ([double]$Camera.hfov -le 0 -or [double]$Camera.hfov -ge 180 -or
        [math]::Abs([double]$Camera.hour - $Hour) -gt .00001 -or
        [double]$Camera.rain -ne $Rain -or [double]$Camera.wet -ne $Rain) {
        throw "Check FOV, clock or weather: $Name"
    }
    if ($Rain) {
        foreach ($Field in 'eye_x','eye_y','eye_z','pitch','yaw','roll','hfov') {
            if ($Camera.$Field -ne $Cameras[2].$Field) { throw "Crossing camera moved: $Field" }
        }
    }
    $Frame = @(); $Cpu = @(); $Gpu = @()
    for ($J=0; $J -lt 120; ++$J) {
        $Row = $Data[$I*120+$J]
        if ($Row.shot -cne $Name -or $Row.sample -cne [string]($J+1)) { throw "Unexpected sample $($J+1) for $Name" }
        $Wall = Read-PosadkaMeasurement $Row.wall_ms
        $Game = Read-PosadkaMeasurement $Row.game_ms
        $Render = Read-PosadkaMeasurement $Row.render_ms
        $Rhi = Read-PosadkaMeasurement $Row.rhi_ms
        $Device = Read-PosadkaMeasurement $Row.gpu_ms
        if ($Wall -le 0 -or $Game -lt 0 -or $Render -lt 0 -or $Rhi -lt 0 -or $Device -lt 0) {
            throw "Invalid timer at $Name sample $J"
        }
        $Frame += $Wall
        if ($Game -gt 0 -and $Render -gt 0) { $Cpu += [math]::Max($Game,[math]::Max($Render,$Rhi)) }
        if ($Device -gt 0) { $Gpu += $Device }
    }
    if ($Cpu.Count -lt 120 -or $Gpu.Count -lt 120) {
        Write-Warning "$Name has unavailable counters. Valid CPU/GPU samples: $($Cpu.Count)/$($Gpu.Count) of 120."
    }
    [array]::Sort($Frame); [array]::Sort($Cpu); [array]::Sort($Gpu)
    [pscustomobject]@{
        shot=$Name
        frame_p50_ms=Get-PosadkaQuantile $Frame .50
        frame_p95_ms=Get-PosadkaQuantile $Frame .95
        cpu_p50_ms=Get-PosadkaQuantile $Cpu .50
        cpu_p95_ms=Get-PosadkaQuantile $Cpu .95
        gpu_p50_ms=Get-PosadkaQuantile $Gpu .50
        gpu_p95_ms=Get-PosadkaQuantile $Gpu .95
        cpu_samples=$Cpu.Count; gpu_samples=$Gpu.Count
    }
}
$Rows | Export-Csv -LiteralPath (Join-Path $Run 'timings.csv') -NoTypeInformation -Encoding UTF8
$Rows
