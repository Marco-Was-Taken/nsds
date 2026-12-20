param(
    [Parameter(Mandatory = $false, Position = 0)]
    [string]$Path = "",

    [switch]$BuildOnly,
    [switch]$Clean,
    [switch]$ExternalWindow,
    [switch]$Sudo,
    [switch]$DryRun
)

$ErrorActionPreference = "Stop"

$runnerScript = Join-Path $PSScriptRoot "run-contiki.ps1"

$params = @{
    Action = if ($Clean) { "clean" } elseif ($BuildOnly) { "build" } else { "run" }
    Runner = "wsl"
    Target = "native"
}

if (-not [string]::IsNullOrWhiteSpace($Path)) {
    $resolved = $Path
    if (-not (Test-Path $resolved)) {
        $candidate = Join-Path $PSScriptRoot $Path
        if (Test-Path $candidate) {
            $resolved = $candidate
        }
    }

    if (Test-Path $resolved -PathType Container) {
        $params["ProjectDir"] = $resolved
    } else {
        $params["CFile"] = $resolved
    }
}

if ($ExternalWindow) { $params["ExternalWindow"] = $true }
if ($Sudo)           { $params["Sudo"] = $true }
if ($DryRun)         { $params["DryRun"] = $true }

& $runnerScript @params
exit $LASTEXITCODE
