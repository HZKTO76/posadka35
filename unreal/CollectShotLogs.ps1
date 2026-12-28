# Collect diagnostics from the two isolated checkouts. Keep local originals intact.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Series)
$ErrorActionPreference = 'Stop'
$Series = (Resolve-Path -LiteralPath $Series).ProviderPath
$Target = Join-Path $Series 'Diagnostics'
[void][IO.Directory]::CreateDirectory($Target)
$Paths = @($env:GITHUB_WORKSPACE, $env:USERPROFILE, $env:UE_ROOT, $Series) |
    Where-Object { $_ } | ForEach-Object { [regex]::Escape($_.Replace('\','/')) }
foreach ($Label in 'Before','After') {
    $Saved = Join-Path $Series "$Label/unreal/Saved"
    $Logs = Join-Path $Saved 'Logs'
    $Shots = Join-Path $Saved 'Shots'
    $Files = @(
        if (Test-Path -LiteralPath $Logs) {
            Get-ChildItem -LiteralPath $Logs -File -Filter 'Posadka-*.log'
        }
        if (Test-Path -LiteralPath $Shots) {
            foreach ($Run in Get-ChildItem -LiteralPath $Shots -Directory) {
                Get-ChildItem -LiteralPath $Run.FullName -File |
                    Where-Object { $_.Name -in 'shots.log','capture.log' }
            }
        }
    )
    foreach ($File in $Files) {
        $Destination = Join-Path $Target "$Label-$($File.Name)"
        $Lines = [IO.File]::ReadAllText($File.FullName).Replace('\','/')
        foreach ($Path in $Paths) { $Lines = $Lines -replace $Path, '<local>' }
        $Lines = $Lines -replace '(?i)[a-z]:/Users/[^/\r\n]+/', '<profile>/'
        $Lines = $Lines -replace '(?im)^.*(?:Authorization:|Bearer |[\w-]*(?:token|password|secret)\s*[=:]).*$', '[redacted]'
        [IO.File]::WriteAllText($Destination, $Lines)
    }
}
