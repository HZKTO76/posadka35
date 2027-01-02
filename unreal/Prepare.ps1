# Compile the editor target, import textures, bake the mesh library, and optionally play.
[CmdletBinding()]
param(
    [string]$Engine = $env:UE_ROOT,
    [switch]$Smoke,
    [switch]$ForPackage,
    [switch]$Play,
    [switch]$PosadkaStory,
    [switch]$PosadkaChapters,
    [switch]$StoryRehearsal,
    [switch]$KrosCarry,
    [switch]$Sever35,
    [switch]$Kharovsk,
    [switch]$StanceTour,
    [switch]$Dusk,
    [switch]$Rain,
    [switch]$Crossing,
    [switch]$MotorTour,
    [switch]$PartsTour,
    [ValidateSet('sarai','klassik','klin','torp','partner','granit','dps','vaz2111','natasha',
                 'vaz2131','vaz2105','vaz2107','vaz2108','vaz21099','vaz2110','vaz2115','vaz2112',
                 'niva','dps_niva','dps_sport','matiz','vaz2103','tico','lanos','vaz2114','vaz2170','vaz1118')][string]$Car,
    [ValidateRange(0,5)][int]$Stars = 0,
    [ValidatePattern('^[1-9][0-9]{0,6}$')][string]$Budget
)
if (($StanceTour -and $MotorTour) -or ($PartsTour -and ($StanceTour -or $MotorTour))) { throw 'Choose one tour per launch.' }
if ($StanceTour -or $MotorTour -or $PartsTour) { $Sever35 = $true }
if ($Car -and $Car -ne 'sarai' -and ($Sever35 -or $Kharovsk)) { throw 'The garage tours use -Car sarai.' }
if ($KrosCarry) {
    if ($Stars -or ($Car -and $Car -notin 'torp','vaz2114')) {
        throw 'The kros rehearsal needs the VAZ-2114 and zero wanted stars.'
    }
    $StoryRehearsal = $true
}
if ($StoryRehearsal) { $PosadkaStory = $true }
if ($PosadkaChapters) {
    if ($PosadkaStory -or $Budget -or $Kharovsk -or $Sever35 -or ($Car -and $Car -notin 'torp','vaz2114')) {
        throw 'Use -PosadkaChapters with a VAZ-2114 separately from other story or garage modes.'
    }
    $Play = $true
}
if ($PosadkaStory -and ($Budget -or $Sever35 -or $Kharovsk)) { throw 'Use -PosadkaStory separately from garage demos and -Budget.' }
if ($Car -or $Stars -or $PosadkaStory) { $Play = $true }
if ($Budget -and ($Sever35 -or $Kharovsk)) { throw 'Use -Budget separately from demo builds and tours.' }
if ($Kharovsk -and $Sever35) { throw 'Use -Kharovsk without -Sever35, -StanceTour, -MotorTour or -PartsTour.' }
$ErrorActionPreference = 'Stop'
if (-not $Engine) { $Engine = Join-Path $env:ProgramFiles 'Epic Games\UE_5.6' }
$Engine = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Engine)
$Project = Join-Path $PSScriptRoot 'Posadka35.uproject'
$VersionFile = Join-Path $Engine 'Engine\Build\Build.version'
$Build = Join-Path $Engine 'Engine\Build\BatchFiles\Build.bat'
$Editor = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$Client = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor.exe'
$Data = Join-Path $PSScriptRoot 'Content\PosadkaData'
$Script = Join-Path $PSScriptRoot 'Content\Python\make_materials.py'
$Logs = Join-Path $PSScriptRoot 'Saved\Logs'
function Get-PosadkaInputSize([string]$File) {
    $Item = Get-Item -LiteralPath $File -Force -ErrorAction SilentlyContinue
    if (-not $Item -or $Item.PSIsContainer) { throw "Missing file: $File" }
    if ($Item.Length -le 0) { throw "Empty file: $File" }
    return $Item.Length
}
# Reject a mismatched editor before extracting data or resaving packages.
foreach ($File in @($VersionFile, $Build, $Editor, $Project, $Script)) {
    [void](Get-PosadkaInputSize $File)
}
$Version = Get-Content -LiteralPath $VersionFile -Encoding UTF8 -Raw | ConvertFrom-Json
if ($Version.MajorVersion -ne 5 -or $Version.MinorVersion -ne 6) {
    throw "Expected Unreal Engine 5.6, found $($Version.MajorVersion).$($Version.MinorVersion) at $Engine"
}
if ($Play -or $Budget -or $Sever35 -or $Kharovsk -or $Dusk -or $Rain -or $Crossing) { [void](Get-PosadkaInputSize $Client) }
if ($Sever35) { [void](Get-PosadkaInputSize (Join-Path $PSScriptRoot 'Content/PosadkaExamples/Sever35.p35save')) }
if ($Kharovsk) { [void](Get-PosadkaInputSize (Join-Path $PSScriptRoot 'Content/PosadkaExamples/Kharovsk.p35save')) }
if (Test-Path -LiteralPath (Join-Path $PSScriptRoot 'SourceData/library.json')) {
    & (Join-Path $PSScriptRoot 'RestoreData.ps1')
}
foreach ($File in @("$Data\runtime\world.json", "$Data\materials.json", "$Data\stats.json")) {
    [void](Get-PosadkaInputSize $File)
}
$Expected = (Get-Content -LiteralPath "$Data\stats.json" -Encoding UTF8 -Raw | ConvertFrom-Json).PSObject.Properties.Name
$Materials = Get-Content -LiteralPath "$Data\materials.json" -Encoding UTF8 -Raw | ConvertFrom-Json
if (-not $Expected) { throw 'No meshes in stats.json' }
if (-not $Materials) { throw 'No materials in materials.json' }
foreach ($Mesh in $Expected) {
    if ($Mesh -notmatch '^\w+$') { throw "Invalid mesh name: $Mesh" }
    [void](Get-PosadkaInputSize "$Data\meshes\$Mesh.p35")
}

# PC body grid, little endian. No wheel masses or render mesh data in this file.
function Assert-PosadkaBodyGrid([string]$Path, [int]$Kg) {
    $Nodes = 7 * 5 * 20
    $Beams = 8363
    if ((Get-PosadkaInputSize $Path) -ne (16 + 16 * $Nodes + 32 * $Beams)) {
        throw "Invalid body grid size: $Path"
    }
    $Reader = [IO.BinaryReader]::new([IO.File]::OpenRead((Convert-Path -LiteralPath $Path)))
    try {
        if ([Text.Encoding]::ASCII.GetString($Reader.ReadBytes(4)) -cne 'P35S' -or
            $Reader.ReadUInt32() -ne 1 -or $Reader.ReadUInt32() -ne $Nodes -or
            $Reader.ReadUInt32() -ne $Beams) { throw "Invalid body grid header: $Path" }
        $Mass = 0.0
        for ($i = 0; $i -lt $Nodes; $i++) {
            for ($j = 0; $j -lt 3; $j++) {
                if (-not ([Math]::Abs($Reader.ReadSingle()) -lt 3.0)) { throw "Invalid node $i in $Path" }
            }
            $M = $Reader.ReadSingle()
                if (-not ($M -gt 0 -and $M -lt 10)) { throw "Invalid node mass $i in $Path" }
            $Mass += $M
        }
        if ([Math]::Abs($Mass + 88.0 - $Kg) -gt 0.001) { throw "Invalid body mass: $Path" }
        for ($i = 0; $i -lt $Beams; $i++) {
            $A = $Reader.ReadUInt16()
            $B = $Reader.ReadUInt16()
            if ($A -ge $B -or $B -ge $Nodes) { throw "Invalid beam endpoints $i in $Path" }
            # K, L0, Y, KN, CD, AX, KB. AX selects the compression stop axis.
            for ($j = 0; $j -lt 7; $j++) {
                $Value = $Reader.ReadSingle()
                if ($j -eq 5) {
                    if ($Value -ne 0 -and $Value -ne 1 -and $Value -ne 2 -and $Value -ne 3) {
                        throw "Invalid beam axis $i in $Path"
                    }
                } elseif (-not ($Value -gt 0) -or [single]::IsInfinity($Value)) {
                    throw "Invalid beam parameter $j on beam $i in $Path"
                }
            }
        }
    } finally { $Reader.Dispose() }
}
$FleetKg = @{saray=1060; klassik=1030; klin=945; torp=970; partner=1090; granit=1080; dps=1150}
foreach ($Body in $FleetKg.Keys) {
    Assert-PosadkaBodyGrid "$Data\runtime\$Body.soft" $FleetKg[$Body]
}
# Utug uses his own P35H and atlases with the shared hero.gait library.
# Only the bake needs external Python. A complete data set is reusable offline.
$CharacterMaps = @('body', 'body_n', 'face', 'face_n', 'face_r')
& (Join-Path $PSScriptRoot 'PrepareUtug.ps1') -Data $Data
# Story assets are staged directly as UFS, including in an Unreal-only checkout.
$Master = Join-Path $PSScriptRoot 'Content/PosadkaStory/Music/r02.mp3'
if ((Get-FileHash -LiteralPath $Master -Algorithm SHA256).Hash -ne '416089212c9acd553dd42c800122c198604a92ed0f9342d648e6c8188c724127') {
    throw 'Expected the original YA TSAREV recording in Content/PosadkaStory/Music'
}
$WardrobeReady = & (Join-Path $PSScriptRoot 'PrepareWardrobe.ps1') -Data $Data
# A complete insert works offline. Never silently drop a damaged installed
# pose, a failed bake or an incomplete set of imported character materials.
function Initialize-PosadkaCarry([string]$Root, [string]$Data, [switch]$Required) {
    $Check = Join-Path $Root 'PrepareCarry.ps1'
    if (Test-Path -LiteralPath (Join-Path $Data 'runtime/kasper_carry.pose')) {
        & $Check -Data $Data -CheckOnly
        return $true
    }
    foreach ($Leaf in 'kasper.json','kasper_cine.json','kasperc.webp','kaspern.webp',
                       'kasper_fc.webp','kasper_fn.webp','kasper_fr.webp','kasper_hc.webp') {
        $File = Join-Path $Root "../ppl/$Leaf"
        if (-not (Test-Path -LiteralPath $File -PathType Leaf)) {
            if ($Required) { throw "Missing kros source $File" }
            Write-Warning "Missing kros source $File. Kasper scenes unavailable. Chapter 37 remains accessible via journal (I)."
            return $false
        }
    }
    try {
        & $Check -Data $Data | Out-Host
    } catch {
        if ($Required -or $_.Exception.Message -notlike 'KasperBake.py requires Python *') { throw }
        Write-Warning "$($_.Exception.Message) Kasper scenes unavailable. Chapter 37 remains accessible via journal (I)."
        return $false
    }
    return $true
}
# Chapter 37 uses the standing melange rig from the existing carry pack.
# The packaged client can start chapters or the wedding without another bake.
# Keep asset preparation separate from -Play, including on a headless build host.
$CarryReady = ($ForPackage -or $PosadkaStory -or $PosadkaChapters) -and
    (Initialize-PosadkaCarry -Root $PSScriptRoot -Data $Data -Required:($ForPackage -or $KrosCarry))
foreach ($Name in $CharacterMaps) {
    [void](Get-PosadkaInputSize "$Data\hero\$Name.png")
    [void](Get-PosadkaInputSize "$Data\utug\$Name.png")
}
foreach ($Name in 'hero.rig', 'hero.gait', 'utug.rig') {
    $Path = "$Data\runtime\$Name"
    $Rig = $Name.EndsWith('.rig')
    $Magic = if ($Rig) { 'P35H' } else { 'P35G' }
    $HeroVersion = if ($Rig) { 2 } else { 1 }
    $ExpectedCount = if ($Rig) { 7 } else { 25 }
    if ((Get-PosadkaInputSize $Path) -gt 32MB) { throw "Oversized character data: $Path" }
    $Reader = [IO.BinaryReader]::new([IO.File]::OpenRead((Convert-Path -LiteralPath $Path)))
    try {
        if ([Text.Encoding]::ASCII.GetString($Reader.ReadBytes(4)) -cne $Magic -or
            $Reader.ReadUInt32() -ne $HeroVersion -or $Reader.ReadUInt32() -ne $ExpectedCount) {
            throw "Invalid character data: $Path"
        }
        if ($Rig) {
            [void]$Reader.BaseStream.Seek(24, [IO.SeekOrigin]::Current)
            for ($i = 0; $i -lt 7; $i++) {
                $Vertices = $Reader.ReadUInt32()
                $Indices = $Reader.ReadUInt32()
                $DeltaCount = $Reader.ReadUInt32()
                if ($Vertices -lt 1 -or $Vertices -gt 160000 -or $Indices -lt 3 -or
                    $Indices -gt 12*$Vertices -or $Indices % 3 -or $DeltaCount -gt $Vertices -or
                    (($DeltaCount -gt 0) -ne ($i -in 1,2))) {
                    throw "Invalid character section $i in $Path"
                }
                $Bytes = 60*$Vertices + 4*$Indices + 28*$DeltaCount
                [void]$Reader.BaseStream.Seek($Bytes, [IO.SeekOrigin]::Current)
            }
            if ($Reader.BaseStream.Position -ne $Reader.BaseStream.Length) { throw "Invalid rig size: $Path" }
        } elseif ($Reader.BaseStream.Length -ne (32 + 25*16 + 2081*(3 + 25*4)*4)) {
            throw "Invalid pose library size: $Path"
        }
    } finally { $Reader.Dispose() }
}

# Keep this reader in sync with PosadkaFit.h and tools/unreal/stance.mjs.
function Assert-PosadkaStance([string]$Path, [string[]]$Meshes) {
    $Size = Get-PosadkaInputSize $Path
    if ($Size -lt 64 -or $Size -gt 8388608) { throw "Invalid suspension data size: $Path" }
    $Profiles = [Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    foreach ($Name in $Meshes) {
        if ($Name -cmatch '^(saray_base|mod_(?!disc_|caliper_).+)$') { [void]$Profiles.Add($Name) }
    }
    $Reader = [IO.BinaryReader]::new([IO.File]::OpenRead((Convert-Path -LiteralPath $Path)))
    try {
        if ([Text.Encoding]::ASCII.GetString($Reader.ReadBytes(4)) -cne 'P35F' -or
            $Reader.ReadUInt32() -ne 1) { throw "Invalid suspension header: $Path" }
        $Count = $Reader.ReadUInt32()
        if ($Count -ne $Profiles.Count -or $Count -lt 32 -or $Count -gt 2048 -or
            $Reader.ReadUInt32() -ne 18) { throw "Invalid suspension profile or map count: $Path" }
        $Mounts = 127.5,-70,28.08, 127.5,70,28.08, -115.5,-70,28.08, -115.5,70,28.08
        for ($i = 0; $i -lt 12; $i++) {
            $D = [Math]::Abs($Reader.ReadSingle() - $Mounts[$i])
            if ([double]::IsNaN($D) -or $D -ge 1 -or ($i % 3 -eq 2 -and $D -ge 0.1)) {
                throw "Invalid wheel mount in $Path"
            }
        }
        for ($i = 0; $i -lt $Count; $i++) {
            $Len = $Reader.ReadByte()
            $Name = [Text.Encoding]::ASCII.GetString($Reader.ReadBytes($Len))
            $Rows = $Reader.ReadUInt16()
            if ($Len -gt 99 -or !$Profiles.Remove($Name) -or $Rows -lt 1 -or $Rows -gt 256) {
                throw "Invalid or duplicate suspension profile $i ($Name) in $Path"
            }
            for ($j = 0; $j -lt $Rows; $j++) {
                $X = $Reader.ReadSingle()
                $Z = $Reader.ReadSingle()
                if ([single]::IsNaN($X) -or [single]::IsNaN($Z) -or [Math]::Abs($X) -ge 300 -or
                    $Z -lt 0 -or $Z -ge 240) { throw "Invalid suspension profile $Name in $Path" }
            }
        }
        # Decode the 18 arch height maps. Zero runs can cross rows but never a map boundary.
        for ($Map = 0; $Map -lt 18; $Map++) {
            $Prev = [int[]]::new(224)
            $Zeros = 0
            for ($x = 0; $x -lt 641; $x++) {
                $Delta = 0
                for ($y = 0; $y -lt 224; $y++) {
                    if ($Zeros) { $Zeros-- }
                    else {
                        $Code = $Reader.ReadByte()
                        if (!$Code) { throw "Invalid zero run in arch map $Map in $Path" }
                        if ($Code -lt 128) { $Zeros = $Code - 1 }
                        elseif ($Code -eq 128) { $Delta += $Reader.ReadUInt16() - 2048 }
                        else { $Delta += $Code - 192 }
                    }
                    $Prev[$y] += $Delta
                    $H = $Prev[$y]
                    if ($H -lt 0 -or ($H -gt 620 -and $H -ne 825)) { throw "Invalid arch height $Map in $Path" }
                }
            }
            if ($Zeros) { throw "Excess data in arch map $Map in $Path" }
        }
        if ($Reader.BaseStream.Position -ne $Size) { throw "Trailing suspension data: $Path" }
    } catch [IO.EndOfStreamException] {
        throw "Truncated suspension data: $Path"
    } finally { $Reader.Dispose() }
}
Assert-PosadkaStance "$Data\runtime\stance.bin" $Expected

# Each waypoint stores X, Y, speed limit, junction id and light axis.
function Assert-PosadkaTraffic([string]$Path) {
    $Length = Get-PosadkaInputSize $Path
    if ($Length -gt 33554432) { throw "Invalid traffic size: $Path" }
    $Reader = [IO.BinaryReader]::new([IO.File]::OpenRead((Convert-Path -LiteralPath $Path)))
    try {
        if ([Text.Encoding]::ASCII.GetString($Reader.ReadBytes(4)) -cne 'P35T' -or
            $Reader.ReadUInt32() -ne 1) { throw "Invalid traffic header: $Path" }
        $Count = $Reader.ReadUInt32()
        if ($Count -lt 10 -or $Count -gt 4096) { throw "Invalid traffic route count: $Path" }
        for ($i = 0; $i -lt $Count; $i++) {
            $N = $Reader.ReadUInt32()
            if ($N -lt 2 -or $N -gt 150000 -or $Reader.ReadUInt32() -gt 1) { throw "Invalid route $i in $Path" }
            [void]$Reader.BaseStream.Seek(20 * $N, [IO.SeekOrigin]::Current)
        }
        if ($Reader.BaseStream.Position -ne $Length) { throw "Incomplete traffic routes: $Path" }
    } finally { $Reader.Dispose() }
}
Assert-PosadkaTraffic "$Data\runtime\traffic.bin"
foreach ($Part in @('head','red','yellow','green')) {
    if ($Expected -notcontains "signal_$Part") { throw "Missing junction mesh signal_$Part" }
}


# P35F v1 stores a signed 16-bit block coordinate pair and 16x16 six-byte cells.
function Assert-PosadkaFlora([string]$Path) {
    $Length = Get-PosadkaInputSize $Path
    $Reader = [IO.BinaryReader]::new([IO.File]::OpenRead((Convert-Path -LiteralPath $Path)))
    try {
        if ($Length -lt 12 -or [Text.Encoding]::ASCII.GetString($Reader.ReadBytes(4)) -cne 'P35F' -or
            $Reader.ReadUInt32() -ne 1) { throw "Invalid flora header: $Path" }
        $Blocks = $Reader.ReadUInt32()
        if (!$Blocks -or $Length -ne (12 + [long]$Blocks * (4 + 256 * 6))) {
            throw "Invalid flora block count or size: $Path"
        }
    } finally { $Reader.Dispose() }
}
Assert-PosadkaFlora "$Data\runtime\flora.bin"

foreach ($Flag in 'ground','meadow') {
    $Rows = @($Materials | Where-Object { $_.$Flag })
    if ($Rows.Count -ne 1 -or $Rows[0].$Flag -isnot [bool] -or
        $Rows[0].type -cne 'Surface' -or $Rows[0].roadSurface) {
        throw "Expected one $Flag surface in materials.json"
    }
}
$Leaves = @($Materials | Where-Object { $_.canopy })
if ($Leaves.Count -ne 1 -or $Leaves[0].canopy -isnot [bool] -or
    $Leaves[0].type -cne 'Cutout' -or !$Leaves[0].base -or $Leaves[0].normal -or $Leaves[0].roadSurface) {
    throw 'Expected one masked branch texture for the birches.'
}
# The coated laminate must keep its own material slot after an incremental bake.
$CarbonRows = @($Materials | Where-Object { $_.type -ceq 'Carbon' })
if ($CarbonRows.Count -ne 1 -or $CarbonRows[0].base -or $CarbonRows[0].normal -or
    $CarbonRows[0].clearCoat -ne 1 -or $CarbonRows[0].clearCoatRoughness -le 0) {
    throw 'Missing carbon finish. Refresh the PosadkaData export.'
}
$CarbonIndex = [array]::IndexOf($Materials,$CarbonRows[0])
# The HUD loads the brand atlas directly, outside the material manifest.
$Textures = @{ t_brands = $true }
foreach ($Material in $Materials) {
    if ($Material.meadow -and ($Material.ground -or $Material.base -or $Material.normal)) {
        throw 'Meadow vertices must use a dedicated untextured surface.'
    }
    $Fields = 'base','normal'
    if ($Material.ground) { $Fields += 'yardBase','yardNormal','mudBase','mudNormal' }
    foreach ($Field in $Fields) {
        $Texture = $Material.$Field
        $Pattern = if ($Field -match 'normal$') { '^n_\w+$' } else { '^t_\w+$' }
        if ($Texture -isnot [string] -or ($Material.ground -and !$Texture) -or
            ($Texture -and $Texture -cnotmatch $Pattern)) {
            throw "Invalid texture in materials.json: $Field=$Texture"
        }
        if ($Texture) { $Textures[$Texture] = $true }
    }
}
foreach ($Texture in $Textures.Keys) {
    [void](Get-PosadkaInputSize "$Data\textures\$Texture.png")
}

# Vinyl is referenced by the tuning menu, not by materials.json. The export
# index fixes both names, so two options cannot share or swap references.
function Assert-PosadkaVinylPng([string]$Name, [int]$Width, [int]$Height, [string]$Folder = "$Data\textures") {
    $Path = "$Folder\$Name.png"
    [void](Get-PosadkaInputSize $Path)
    $Bytes = [IO.File]::ReadAllBytes((Convert-Path -LiteralPath $Path))
    # PNG signature, IHDR with big-endian dimensions and 8-bit RGBA, then a complete IEND.
    if ($Bytes.Length -lt 57 -or
        [BitConverter]::ToString($Bytes, 0, 16) -cne '89-50-4E-47-0D-0A-1A-0A-00-00-00-0D-49-48-44-52' -or
        [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($Bytes, 16)) -ne $Width -or
        [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($Bytes, 20)) -ne $Height -or
        $Bytes[24] -ne 8 -or $Bytes[25] -ne 6 -or
        [BitConverter]::ToString($Bytes, $Bytes.Length - 12, 12) -cne '00-00-00-00-49-45-4E-44-AE-42-60-82') {
        throw "Expected a ${Width}x${Height} RGBA8 PNG: $Path"
    }
}
function Assert-PosadkaWrapTexture($Key, [string]$Name, [int]$Width, [int]$Height) {
    if ($Key -isnot [string] -or $Key -cne $Name) {
        throw "Invalid wrap texture in world.json: expected $Name, got '$Key'"
    }
    Assert-PosadkaVinylPng $Name $Width $Height
    $Path = "$Data\textures\$Name.png"
    $Hash = (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash
    if ($WrapFiles.ContainsKey($Hash)) { throw "Duplicate wrap files: $($WrapFiles[$Hash]) and $Name" }
    $WrapFiles[$Hash] = $Name
}
$World = Get-Content -LiteralPath "$Data\runtime\world.json" -Encoding UTF8 -Raw | ConvertFrom-Json

# Separate from stats.json. Check P35M sections before starting the editor.
# Vertex/index budgets and the steering material slot match the native baker.
function Assert-PosadkaPanel([string]$Path, [bool]$SteeringSplit) {
    $Length = Get-PosadkaInputSize $Path
    $Reader = [IO.BinaryReader]::new([IO.File]::OpenRead((Convert-Path -LiteralPath $Path)))
    try {
        if ([Text.Encoding]::ASCII.GetString($Reader.ReadBytes(4)) -cne 'P35M' -or
            $Reader.ReadUInt32() -ne 1) { throw "Invalid panel header: $Path" }
        $Sections = $Reader.ReadUInt32()
        if ($Sections -lt 1 -or $Sections -gt 64 -or ($SteeringSplit -and $Sections -lt 2)) {
            throw "Invalid panel section count: $Path"
        }
        $VerticesLeft = 524288
        $IndicesLeft = 1572864
        for ($s = 0; $s -lt $Sections; $s++) {
            $Mat = $Reader.ReadUInt32()
            $Vertices = $Reader.ReadUInt32()
            $Indices = $Reader.ReadUInt32()
            if ($Mat -ge $Materials.Count -or $Materials[$Mat].type -cnotin @('Surface','Glass','Cutout','Paint','Carbon') -or
                ($SteeringSplit -and $s -eq 1 -and $Mat -ne 1)) { throw "Invalid panel material in section $s of $Path" }
            if ($Vertices -lt 3 -or $Vertices -gt $VerticesLeft -or $Indices -lt 3 -or
                $Indices -gt $IndicesLeft -or $Indices % 3) { throw "Invalid panel section $s in $Path" }
            $VerticesLeft -= $Vertices
            $IndicesLeft -= $Indices
            [void]$Reader.BaseStream.Seek(36*$Vertices + 4*$Indices, [IO.SeekOrigin]::Current)
        }
        if ($Reader.BaseStream.Position -ne $Length) { throw "Invalid panel length: $Path" }
    } catch [IO.EndOfStreamException] {
        throw "Truncated panel: $Path"
    } finally { $Reader.Dispose() }
}
$PanelBodies = @('saray','klassik','klin','torp','partner','granit','dps')
if ($World.vehicles -isnot [array] -or $World.vehicles.Count -ne $PanelBodies.Count) {
    throw 'Expected seven vehicle bodies in world.json'
}
$PanelNames = @()
for ($i = 0; $i -lt $PanelBodies.Count; $i++) {
    $Body = $World.vehicles[$i].body
    if ($Body -cne $PanelBodies[$i]) { throw "Unexpected vehicle body at index $i in world.json" }
    for ($j = 0; $j -lt 15; $j++) {
        $Part = '{0}_{1}' -f $Body,$j
        Assert-PosadkaPanel "$Data\panels\$Part.p35" ($i -gt 0 -and $j -eq 0)
        $PanelNames += "panel_$Part"
    }
}
foreach ($Variant in 'base','hood','lampL','lampR','grille','wingL','wingR','sideL','sideR','doorFL','doorFR','doorRL','doorRR','boot') {
    $Part = "saray_$Variant"
    Assert-PosadkaPanel "$Data\panels\$Part.p35" $false
    $PanelNames += "panel_$Part"
}
if ($World.meadow -isnot [array] -or $World.meadow.Count -ne 6) {
    throw 'Expected six meadow meshes in world.json'
}
for ($i = 0; $i -lt 6; $i++) {
    if ($World.meadow[$i] -cne "tuft_$i" -or $Expected -cnotcontains "tuft_$i") {
        throw "Missing or misplaced meadow mesh tuft_$i"
    }
}
# M_CrashSurface and the workshop select the same two independent modules.
if ($Expected -cnotcontains 'mod_hood_6') { throw 'Missing engine bay mod_hood_6' }
foreach ($Family in 'boost','air') {
    $Levels = $World.vehicles[0].custom.motor.$Family
    if ($Levels -isnot [array] -or $Levels.Count -ne 4) { throw "Expected four engine levels: $Family" }
    for ($i = 0; $i -lt 4; $i++) {
        $Part = "mod_${Family}_$i"
        if ($Levels[$i] -cne $Part -or $Expected -cnotcontains $Part) { throw "Missing engine module: $Part" }
    }
}
$Wrap = @($World.vehicles[0].custom.menu | Where-Object { $_.id -ceq 'wrap' })
if ($Wrap.Count -ne 1 -or $Wrap[0].options -isnot [array] -or $Wrap[0].options.Count -lt 2) {
    throw 'Expected one vinyl menu with stock and wrap options in world.json'
}
$WrapFiles = @{}
for ($i = 0; $i -lt $Wrap[0].options.Count; $i++) {
    $Option = $Wrap[0].options[$i]
    if ($null -eq $Option.panels -or $Option.panels -lt 1 -or $Option.panels -gt 31 -or
        ($i -eq 0 -and $Option.panels -ne 31)) { throw "Invalid wrap panels for option $i" }
    Assert-PosadkaWrapTexture $Option.atlas ('t_wrap_{0:D2}' -f $i) 2048 2048
    Assert-PosadkaWrapTexture $Option.thumb ('t_wrapcard_{0:D2}' -f $i) 384 288
}

# The first 23 tiles in the wheel atlas use the slot order. The rest are stock designs.
Assert-PosadkaVinylPng 't_rimcards' 2048 1024 "$PSScriptRoot\Content\Python\Workshop"
Assert-PosadkaVinylPng 't_rimmarks' 1024 256 "$PSScriptRoot\Content\Python\Workshop"
$Rims = @($World.vehicles[0].custom.slots | Where-Object { $_.id -ceq 'rims' })
if ($Rims.Count -ne 1 -or $Rims[0].options.Count -ne 23) { throw 'Expected 23 rim designs' }
for ($i = 0; $i -lt 23; $i++) {
    if ($Rims[0].options[$i].bySize[2][1] -cne "mod_rims_${i}_s2_r") {
        throw "The rim order changed at $i. Rebuild the wheel atlas."
    }
}

# One 512x512 A8 mask per catalogue entry, in the same order as the 16x8 HUD grid.
Assert-PosadkaVinylPng 't_stamps' 2048 1024
Assert-PosadkaVinylPng 't_clear' 4 4
$Stickers = $World.vehicles[0].custom.stickers
if ($Stickers -isnot [array] -or $Stickers.Count -ne 110) { throw 'Expected 110 stickers in world.json' }
[void](Get-PosadkaInputSize "$Data\runtime\fonts.p35font")
[void](Get-PosadkaInputSize "$Data\runtime\Fonts.md")
$StampPath = "$Data\runtime\stamps.bin"
$Stride = 512 * 512
if ((Get-PosadkaInputSize $StampPath) -ne $Stickers.Count * $Stride) { throw "Invalid mask count: $StampPath" }
$Masks = [IO.File]::ReadAllBytes((Convert-Path -LiteralPath $StampPath))
$StickerIds = @{}
for ($i = 0; $i -lt $Stickers.Count; $i++) {
    $Sticker = $Stickers[$i]
    if ($Sticker.id -isnot [string] -or $Sticker.id -notmatch '^[a-z0-9_]+$' -or
        $StickerIds.ContainsKey($Sticker.id) -or $Sticker.lettering -isnot [bool] -or
        [string]::IsNullOrWhiteSpace($Sticker.name) -or [string]::IsNullOrWhiteSpace($Sticker.group) -or
        $Sticker.width -lt 0.02 -or $Sticker.width -gt 4.6 -or
        $Sticker.height -lt 0.02 -or $Sticker.height -gt 4.6) {
        throw "Invalid sticker entry $i in world.json"
    }
    $StickerIds[$Sticker.id] = $true
    # All original decals have opaque ink, including the two gradients.
    if ([Array]::IndexOf($Masks, [byte]255, $i * $Stride, $Stride) -lt 0) {
        throw "Missing ink in mask $i ($($Sticker.id)): $StampPath"
    }
}
$Masks = $null

# Match the mono int16 clips in PosadkaMotor.h and PosadkaRoomTone.h.
function Get-PosadkaClipSize([string]$Name) {
    $Path = "$Data\runtime\fx\$Name.pcm"
    $Size = Get-PosadkaInputSize $Path
    if ($Size -lt 64 -or ($Size % 2)) { throw "Invalid PCM size: $Path" }
    return $Size
}
foreach ($Clip in 'road','gear.0','gear.1','tick.0','tick.1','on','wind','gwind','wtyre') {
    [void](Get-PosadkaClipSize $Clip)
}
foreach ($Rpm in 850,1500,2300,3300,4500,6000) {
    if ((Get-PosadkaClipSize "E${Rpm}C") -ne (Get-PosadkaClipSize "E${Rpm}L")) {
        throw "Different PCM lengths: E${Rpm}C.pcm and E${Rpm}L.pcm"
    }
}
New-Item -ItemType Directory -Force -Path $Logs | Out-Null
& $Build Posadka35Editor Win64 Development "-Project=$Project" -WaitMutex -NoHotReloadFromIDE
if ($LASTEXITCODE -ne 0) { throw "Editor build failed ($LASTEXITCODE)" }
function Invoke-PosadkaImport([string]$Name, [string]$Marker, [string[]]$Options) {
    $Log = Join-Path $Logs ("Posadka-" + $Name + "-" + [Guid]::NewGuid().ToString('N') + ".log")
    # UE parses the raw command line. Quotes must enclose the value after '='.
    $Arguments = @('"' + $Project + '"') + $Options + @(
        '-unattended', '-nop4', '-nosplash', '-stdout', '-FullStdOutLogOutput', ('-abslog="' + $Log + '"'))
    Write-Host "Posadka $Name log: $Log"
    $ExitCode = & (Join-Path $PSScriptRoot 'Invoke-PosadkaProcess.ps1') -Binary $Editor -Arguments $Arguments -WorkingDirectory $PSScriptRoot -Log $Log
    if ($ExitCode -ne 0 -or -not (Test-Path -LiteralPath $Log -PathType Leaf) -or
        -not (Select-String -LiteralPath $Log -Pattern $Marker -Quiet) -or
        ($Name -eq 'smoke' -and (Select-String -LiteralPath $Log -SimpleMatch -Pattern 'POSADKA_SMOKE_FAILED' -Quiet))) {
        throw "Posadka $Name failed (exit $ExitCode). Inspect $Log"
    }
    if ($Name -eq 'smoke' -and $PosadkaStory -and
        (-not (Select-String -LiteralPath $Log -Pattern 'POSADKA_STORY_PAIR_OK' -Quiet) -or
         -not (Select-String -LiteralPath $Log -Pattern 'POSADKA_REUNION_OK' -Quiet))) {
        throw "Story handover did not pass. Inspect $Log"
    }
    if ($Name -eq 'meshes' -and -not (Select-String -LiteralPath $Log -Pattern 'POSADKA_STEERING_OK bodies=6\b' -Quiet)) {
        throw "Steering wheel separation failed. Inspect $Log"
    }
    if ($Name -eq 'meshes' -and -not (Select-String -LiteralPath $Log -Pattern 'POSADKA_REFINED_OK bodies=6\b' -Quiet)) {
        throw "Player mesh subdivision failed. Inspect $Log"
    }
    if ($Name -eq 'meshes' -and -not (Select-String -LiteralPath $Log -Pattern "POSADKA_PANELS_OK meshes=$($PanelNames.Count)\b" -Quiet)) {
        throw "Body panel bake failed. Inspect $Log"
    }
    if ($Name -eq 'materials' -and -not (Select-String -LiteralPath $Log -Pattern 'POSADKA_HERO_OK materials=5 textures=5\b' -Quiet)) {
        throw "Missing character materials. Inspect $Log"
    }
    if ($Name -eq 'materials' -and -not (Select-String -LiteralPath $Log -Pattern 'POSADKA_UTUG_OK materials=5 textures=5\b' -Quiet)) {
        throw "Missing Utug materials. Inspect $Log"
    }
    if ($Name -eq 'materials' -and $CarryReady -and (
        -not (Select-String -LiteralPath $Log -Pattern 'POSADKA_KASPER_OK materials=5 textures=5\b' -Quiet) -or
        -not (Select-String -LiteralPath $Log -Pattern 'POSADKA_KASPER_MELANGE_OK materials=1 textures=2\b' -Quiet))) {
        throw "Missing Kasper wedding materials. Inspect $Log"
    }
    if ($WardrobeReady -and $Name -eq 'materials' -and -not (Select-String -LiteralPath $Log -Pattern 'POSADKA_WARDROBE_OK outfits=6\b' -Quiet)) {
        throw "Missing wardrobe materials. Inspect $Log"
    }
    if ($Name -eq 'materials' -and -not (Select-String -LiteralPath $Log -Pattern 'POSADKA_WEATHER_OK roads=3\b' -Quiet)) {
        throw "Road shader import failed. Inspect $Log"
    }
    if ($Name -eq 'materials' -and -not (Select-String -LiteralPath $Log -Pattern 'POSADKA_STREET_OK instances=[1-9][0-9]*\b' -Quiet)) {
        throw "Street material import failed. Inspect $Log"
    }
    if ($Name -eq 'materials') {
        if (-not (Select-String -LiteralPath $Log -Pattern 'POSADKA_RAIN_OK materials=1\b' -Quiet)) {
            throw "Missing rain material. Inspect $Log"
        }
        foreach ($Layer in 'GROUND','MEADOW','CANOPY','SPRUCE','SPRUCE_BARK') {
            if (-not (Select-String -LiteralPath $Log -Pattern "POSADKA_${Layer}_OK instances=1\b" -Quiet)) {
                throw "Missing $Layer shader. Inspect $Log"
            }
        }
    }
    if ($Name -eq 'materials' -and -not (Select-String -LiteralPath $Log -Pattern 'POSADKA_CRASH_OK materials=5 instances=34\b' -Quiet)) {
        throw "Missing deformable materials. Inspect $Log"
    }
    if ($Name -eq 'materials' -and -not (Select-String -LiteralPath $Log -Pattern 'POSADKA_GARAGE_OK instances=10\b' -Quiet)) {
        throw "Missing workshop materials. Inspect $Log"
    }
}
# Forward slashes also keep \n in a directory name out of Python's command-line escapes.
$PythonScript = $Script.Replace('\', '/')
Invoke-PosadkaImport 'materials' "POSADKA_MATERIALS_OK materials=7 .*instances=$($Materials.Count)\b" @('-run=pythonscript', ('-script="' + $PythonScript + '"'))
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Textures\t_rimcards.uasset")
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Textures\t_rimmarks.uasset")
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Textures\t_tree_cells.uasset")
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Textures\FenceBase.uasset")
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Textures\FenceNormal.uasset")
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Materials\M_Fence.uasset")
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Materials\MI_Fence.uasset")
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Materials\M_Pitch.uasset")
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Materials\MI_Pitch.uasset")
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Materials\M_Platform.uasset")
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Materials\MI_Platform.uasset")
foreach ($Map in 'PlatformBase','PlatformNormal','PlatformRuns') {
    [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Textures\$Map.uasset")
}
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Materials\M_Kubena.uasset")
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Materials\MI_Kubena.uasset")
foreach ($Map in 'KubenaFlow','KubenaDepth') {
    [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Textures\$Map.uasset")
}
foreach ($Map in 'PitchGrassBase','PitchGrassNormal','PitchTrackBase','PitchTrackNormal','PitchLayout') {
    [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Textures\$Map.uasset")
}
if (-not (Test-Path -LiteralPath "$PSScriptRoot\Content\Posadka\MPC_Weather.uasset") -or
    -not (Test-Path -LiteralPath "$PSScriptRoot\Content\Posadka\Materials\M_Road.uasset")) {
    throw 'Weather collection or road material is missing.'
}
foreach ($Id in (@(1)+(27..35))) {
    [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Materials\MI_Garage_$Id.uasset")
}
foreach ($Kind in 'Ground','Meadow','Canopy','Spruce','SpruceBark','Carbon','CrashCarbon','Rain') {
    [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Materials\M_$Kind.uasset")
}
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Materials\MI_SpruceBark.uasset")
foreach ($Name in @("MI_$CarbonIndex", "MI_Crash_$CarbonIndex")) {
    [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Materials\$Name.uasset")
}
if ($WardrobeReady) {
    foreach ($Role in 'hero','utug') {
        foreach ($Slot in 1..3) {
            foreach ($Leaf in 'M_Body','Textures/body','Textures/body_n') {
                [void](Get-PosadkaInputSize "$PSScriptRoot/Content/Posadka/Wardrobe/${Role}_$Slot/$Leaf.uasset")
            }
        }
    }
}
foreach ($Kind in @('Body', 'Face', 'Hair', 'Eye', 'Detail')) {
    [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Hero\M_$Kind.uasset")
    [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Utug\M_$Kind.uasset")
}
if ($CarryReady) {
    foreach ($Leaf in 'M_Body','M_Face','M_Hair','M_Eye','M_Detail','Melange/M_Body') {
        [void](Get-PosadkaInputSize "$PSScriptRoot/Content/Posadka/Kasper/$Leaf.uasset")
    }
}
foreach ($Name in $CharacterMaps) {
    [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Utug\Textures\$Name.uasset")
}
Invoke-PosadkaImport 'meshes' "POSADKA_MESHES_OK $($Expected.Count)\b" @('-run=PosadkaBake')
foreach ($Side in 'l','r') {
    [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\SM_niva_mirror_$Side.uasset")
}
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\SM_fence_15.uasset")
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\SM_fence_34.uasset")
[void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\SM_kubena_73.uasset")
foreach ($Hub in 'vaz','daewoo','lanos','niva') {
    foreach ($Cap in 0..3) {
        [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\SM_mount_${Hub}_$Cap.uasset")
    }
}
foreach ($Panel in $PanelNames) {
    [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\SM_$Panel.uasset")
}
# Обе пятидверки используют собственные панели, колпаки и шины.
foreach ($Hatch in 'tico','lanos') {
    foreach ($Index in 0..14) {
        [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\SM_panel_${Hatch}_$Index.uasset")
    }
    foreach ($Side in 'l','r') {
        foreach ($Item in 'tyre','rim0','rim1','rim2','rim3') {
            [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\SM_stock_${Hatch}_${Item}_$Side.uasset")
        }
    }
}
foreach ($CarType in 'klassik','vaz2103','granit','partner','vaz21099','vaz2110','vaz2105','vaz2107','tico','lanos') {
    if ($CarType -in 'granit','partner' -and (Test-Path -LiteralPath "$Data\${CarType}_source.json")) { continue }
    $PanelsToCheck = if ($CarType -in 'tico','lanos') { 2,3,5,6,7 }
        elseif ($CarType -in 'klassik','vaz2103','vaz2105','vaz2107') { 2,3,5,6,7,14 }
        else { 14 }
    foreach ($Style in 1,2) {
        foreach ($Index in $PanelsToCheck) {
            $StyleMesh = 'SM_panel_{0}_{1}_style{2}.uasset' -f $CarType,$Index,$Style
            [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\$StyleMesh")
        }
    }
}
foreach ($Body in $FleetKg.Keys) {
    if ($Body -ne 'saray') { [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\SM_drive_$Body.uasset") }
    if ($Body -in 'torp','klin','klassik' -and -not (Test-Path -LiteralPath "$Data\${Body}_source.json")) {
        [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\SM_spot_$Body.uasset")
    }
    # Тормоза исходной 2114 также запекаются для Lanos из панели-донора.
    if ($Body -eq 'saray' -or ($Body -ne 'torp' -and (Test-Path -LiteralPath "$Data\$($Body)_source.json"))) { continue }
    foreach ($Corner in 0..3) {
        $Brake = 'SM_{0}_brake_{1}.uasset' -f $Body,$Corner
        [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\$Brake")
    }
}
foreach ($Type in 'steel','alloy') {
    foreach ($Side in 'l','r') {
        foreach ($Item in 'tyre','rim0','rim1','rim2','rim3') {
            $StockPart = 'SM_stock_{0}_{1}_{2}.uasset' -f $Type,$Item,$Side
            [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\$StockPart")
        }
    }
}
foreach ($Mesh in $Expected) {
    if ($Mesh -cmatch '^mod_splitter_[0-4]$') {
        [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\SM_${Mesh}_low.uasset")
    }
    if ($Mesh -cmatch '^mod_(mirror|platebg|plateframe)_') {
        foreach ($Suffix in 'a','b') {
            [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\SM_${Mesh}_$Suffix.uasset")
        }
    }
    if ($Mesh -cmatch '^mod_headlight_' -and $Mesh -cne 'mod_headlight_0') {
        foreach ($Suffix in 'a','b','grille') {
            [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\SM_${Mesh}_$Suffix.uasset")
        }
    }
    [void](Get-PosadkaInputSize "$PSScriptRoot\Content\Posadka\Meshes\SM_$Mesh.uasset")
}
if ($Smoke) {
    $SmokeOptions = @('-game','-dx12','-PosadkaSmoke','-windowed','-ResX=1280','-ResY=720','-nosound')
    if ($PosadkaStory) { $SmokeOptions += '-PosadkaStory' }
    Invoke-PosadkaImport 'smoke' 'POSADKA_SMOKE_OK\b' $SmokeOptions
}
Write-Host "Ready: $($Expected.Count) meshes, $($PanelNames.Count) body panels, $($Materials.Count) materials"
if ($Play -or $Budget -or $Sever35 -or $Kharovsk -or $Dusk -or $Rain -or $Crossing) {
    $Options = @('-game', '-dx12', '-windowed', '-ResX=1600', '-ResY=900', '-log')
    if ($PosadkaStory) { $Options += '-PosadkaStory' }
    if ($PosadkaChapters) { $Options += '-PosadkaChapters' }
    if ($StoryRehearsal) { $Options += '-StoryRehearsal' }
    if ($KrosCarry) { $Options += '-KrosCarry' }
    if ($Budget) { $Options += "-Budget=$Budget" }
    if ($Stars) { $Options += "-Stars=$Stars" }
    if ($Car) { $Options += "-Car=$($Car.ToLowerInvariant())" }
    if ($Sever35) { $Options += '-Sever35' }
    if ($Kharovsk) { $Options += '-Kharovsk' }
    if ($StanceTour) { $Options += '-StanceTour' }
    if ($MotorTour) { $Options += '-MotorTour' }
    if ($PartsTour) { $Options += '-PartsTour' }
    if ($Dusk) { $Options += '-Dusk' }
    if ($Rain) { $Options += '-Rain' }
    if ($Crossing) { $Options += '-Crossing' }
    & $Client $Project @Options
}
