# Parse the real preparation script and run only the foliage log guard on synthetic data.
# No Editor, asset creation or writes to the working tree.
$ErrorActionPreference = 'Stop'
$prepare = (Resolve-Path -LiteralPath "$PSScriptRoot/../Prepare.ps1").Path
$tokens = $null
$issues = $null
$syntax = [System.Management.Automation.Language.Parser]::ParseFile($prepare,[ref]$tokens,[ref]$issues)
if ($issues) { throw ($issues -join [Environment]::NewLine) }
$loop = @($syntax.FindAll({
    param($node)
    $node -is [System.Management.Automation.Language.ForEachStatementAst] -and
        $node.Variable.VariablePath.UserPath -eq 'Layer' -and $node.Extent.Text.Contains('POSADKA_')
}, $true))
if ($loop.Count -ne 1) { throw 'Expected the foliage material log check in Prepare.ps1' }
$matcher = [scriptblock]::Create($loop[0].Extent.Text)
$Log = [IO.Path]::GetTempFileName()
try {
    $layers = @('GROUND','MEADOW','CANOPY','SPRUCE','SPRUCE_BARK')
    $valid = @($layers | ForEach-Object { "POSADKA_${_}_OK instances=1" })
    Set-Content -LiteralPath $Log -Value $valid
    & $matcher
    $rejected = 0
    foreach ($layerId in 'SPRUCE','SPRUCE_BARK') {
        foreach ($count in -1,0,2,10) {
            $sample = @($valid | Where-Object { $_ -ne "POSADKA_${layerId}_OK instances=1" })
            if ($count -ge 0) { $sample += "POSADKA_${layerId}_OK instances=$count" }
            Set-Content -LiteralPath $Log -Value $sample
            try {
                & $matcher
                throw "Accepted a missing or wrong count for $layerId"
            } catch {
                if (!$_.Exception.Message.StartsWith("Missing $layerId shader.")) { throw }
                $rejected++
            }
        }
    }
    Write-Output "Prepare.ps1 parse OK. One valid set accepted. Invalid counts rejected $rejected/8."
} finally {
    [IO.File]::Delete($Log)
}
