param(
    [Parameter(Mandatory = $true)]
    [string]$JavaFile,

    [string]$Master = "spark://127.0.0.1:7077"
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path $JavaFile)) {
    throw "File not found: $JavaFile"
}

$resolvedFile = (Resolve-Path $JavaFile).Path
$sparkDir = (Resolve-Path $PSScriptRoot).Path

# Walk up from the Java file to find the nearest Maven module pom.xml
$dir = Split-Path $resolvedFile -Parent
$moduleDir = $null
while ($dir -and ($dir.Length -ge $sparkDir.Length)) {
    if (Test-Path (Join-Path $dir "pom.xml")) {
        $moduleDir = $dir
        break
    }
    $dir = Split-Path $dir -Parent
}

if (-not $moduleDir) {
    throw "Could not find a Maven pom.xml above $resolvedFile inside $sparkDir"
}

# Derive fully-qualified class name from package declaration + file name
$content = Get-Content $resolvedFile -Raw
$className = [System.IO.Path]::GetFileNameWithoutExtension($resolvedFile)
if ($content -match '(?m)^\s*package\s+([\w\.]+)\s*;') {
    $mainClass = "$($Matches[1]).$className"
} else {
    $mainClass = $className
}

$relModule = $moduleDir.Substring($sparkDir.Length).TrimStart('\', '/').Replace('\', '/')

# Select JDK 17/21 for Maven build
$jdkCandidates = @(
    (Get-ChildItem "$env:USERPROFILE\.jdks" -Directory -Filter "*17*" -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName),
    "C:\Program Files\Java\jdk-17",
    "C:\Program Files\Java\jdk-21",
    (Get-ChildItem "$env:USERPROFILE\.jdks" -Directory -Filter "*21*" -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName)
) | Where-Object { $_ -and (Test-Path (Join-Path $_ "bin\java.exe")) }

if ($jdkCandidates.Count -gt 0) {
    $env:JAVA_HOME = $jdkCandidates[0]
    $env:PATH = "$(Join-Path $jdkCandidates[0] 'bin');$env:PATH"
}

Write-Host "Building module '$relModule' ($mainClass)..." -ForegroundColor Cyan
& mvn -f (Join-Path $sparkDir "pom.xml") -pl $relModule package -DskipTests
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

$targetDir = Join-Path $moduleDir "target"
$jarFile = Get-ChildItem $targetDir -Filter "*.jar" |
    Where-Object { $_.Name -notlike "original-*" } |
    Select-Object -First 1

if (-not $jarFile) {
    throw "No packaged JAR found in $targetDir"
}

function Convert-ToWslPath([string]$winPath) {
    $p = $winPath.Replace('\', '/')
    if ($p -match '^([A-Za-z]):/(.*)$') {
        return "/mnt/$($Matches[1].ToLower())/$($Matches[2])"
    }
    return $p
}

$wslModuleDir = Convert-ToWslPath $moduleDir
$wslJarPath = Convert-ToWslPath $jarFile.FullName

Write-Host "Submitting $mainClass to $Master ..." -ForegroundColor Green
wsl bash -lc "cd '$wslModuleDir' && /opt/spark/bin/spark-submit --class '$mainClass' --master '$Master' '$wslJarPath' '$Master' '$wslModuleDir/'"
exit $LASTEXITCODE
