param(
    [Parameter(Mandatory = $true)]
    [string]$MainClass,

    [ValidateSet("template", "tutorial", "exam")]
    [string]$Module = "template",

    [string[]]$AppArgs = @()
)

$ErrorActionPreference = "Stop"

# Pick a Spark 4.3-compatible JDK (Java 21 preferred because spark-tutorial targets Java 21; fallback to Java 17)
$jdkCandidates = @(
    "C:\Program Files\Java\jdk-21",
    (Get-ChildItem "$env:USERPROFILE\.jdks" -Directory -Filter "*21*" -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName),
    (Get-ChildItem "$env:USERPROFILE\.jdks" -Directory -Filter "*17*" -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName),
    "C:\Program Files\Java\jdk-17"
) | Where-Object { $_ -and (Test-Path (Join-Path $_ "bin\java.exe")) }

if ($jdkCandidates.Count -gt 0) {
    $selectedJdk = $jdkCandidates[0]
    $javaExe = Join-Path $selectedJdk "bin\java.exe"
    $env:JAVA_HOME = $selectedJdk
    $env:PATH = "$(Join-Path $selectedJdk 'bin');$env:PATH"
    Write-Host "Using JDK: $selectedJdk" -ForegroundColor Cyan
} else {
    $javaExe = "java"
    Write-Warning "No JDK 21/17 found automatically; falling back to current JAVA_HOME ($env:JAVA_HOME)."
}

# Avoid "Invalid Spark URL" errors on Windows hostnames containing underscores (e.g. Notebook_Marco)
$env:SPARK_LOCAL_IP = "127.0.0.1"

$sparkDir = $PSScriptRoot
$repoRoot = Split-Path -Parent $sparkDir
$moduleDir = switch ($Module) {
    "exam"     { "spark-exam" }
    "tutorial" { "spark-tutorial" }
    default    { "spark-lab-template" }
}

# Required JVM module opens + driver bind props for Apache Spark 4.3 on Java 17/21
$jvmOpts = @(
    "--add-opens=java.base/java.lang=ALL-UNNAMED",
    "--add-opens=java.base/java.lang.invoke=ALL-UNNAMED",
    "--add-opens=java.base/java.lang.reflect=ALL-UNNAMED",
    "--add-opens=java.base/java.io=ALL-UNNAMED",
    "--add-opens=java.base/java.net=ALL-UNNAMED",
    "--add-opens=java.base/java.nio=ALL-UNNAMED",
    "--add-opens=java.base/java.util=ALL-UNNAMED",
    "--add-opens=java.base/java.util.concurrent=ALL-UNNAMED",
    "--add-opens=java.base/java.util.concurrent.atomic=ALL-UNNAMED",
    "--add-opens=java.base/jdk.internal.ref=ALL-UNNAMED",
    "--add-opens=java.base/sun.nio.ch=ALL-UNNAMED",
    "--add-opens=java.base/sun.nio.cs=ALL-UNNAMED",
    "--add-opens=java.base/sun.security.action=ALL-UNNAMED",
    "--add-opens=java.base/sun.util.calendar=ALL-UNNAMED",
    "--add-opens=java.security.jgss/sun.security.krb5=ALL-UNNAMED",
    "-Dspark.driver.host=127.0.0.1",
    "-Dspark.driver.bindAddress=127.0.0.1"
)

$execArgsList = @()
$execArgsList += $jvmOpts
$execArgsList += "-classpath"
$execArgsList += "%classpath"
$execArgsList += $MainClass
if ($AppArgs.Count -gt 0) {
    $execArgsList += $AppArgs
}
$execArgsStr = $execArgsList -join " "

Push-Location $repoRoot
try {
    & mvn -f (Join-Path $sparkDir "pom.xml") -pl $moduleDir compile exec:exec "-Dexec.executable=$javaExe" "-Dexec.args=$execArgsStr"
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
} finally {
    Pop-Location
}
