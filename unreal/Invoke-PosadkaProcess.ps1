# Keep the original process handle through WaitForExit. Windows PowerShell
# 5.1 can otherwise lose ExitCode for processes started via Start-Process.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Binary,
    [Parameter(Mandatory)][string[]]$Arguments,
    [Parameter(Mandatory)][string]$WorkingDirectory,
    [Parameter(Mandatory)][string]$Log,
    [int]$TimeoutMs = -1
)
$ErrorActionPreference = 'Stop'
$Info = [Diagnostics.ProcessStartInfo]::new()
$Info.FileName = $Binary
# UE expects the quotes around values such as -abslog="path with spaces".
$Info.Arguments = $Arguments -join ' '
$Info.WorkingDirectory = $WorkingDirectory
$Info.UseShellExecute = $false
$Child = [Diagnostics.Process]::Start($Info)
try {
    if (-not $Child.WaitForExit($TimeoutMs)) {
        throw "Timeout. Check process $($Child.Id) and $Log"
    }
    return $Child.ExitCode
} finally {
    $Child.Dispose()
}
