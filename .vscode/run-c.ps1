param(
    [Parameter(Mandatory = $true)]
    [string]$CFile
)

$ErrorActionPreference = "Stop"
$workspaceRoot = Split-Path $PSScriptRoot -Parent
$contikiDir = Join-Path $workspaceRoot "contiki-ng"

$resolved = (Resolve-Path $CFile).Path
if ($resolved.StartsWith($contikiDir + "\", [System.StringComparison]::OrdinalIgnoreCase)) {
    & (Join-Path $contikiDir "run-contiki.ps1") -Action run -Runner wsl -CFile $resolved -Target native
    exit $LASTEXITCODE
} else {
    & (Join-Path $workspaceRoot "mpi\run-mpi.ps1") -CFile $resolved -NumProcs 4
    exit $LASTEXITCODE
}
