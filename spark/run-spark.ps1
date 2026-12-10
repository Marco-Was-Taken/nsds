param(
    [Parameter(Mandatory = $false)]
    [string]$MainClass = "",

    [ValidateSet("template", "tutorial", "practice", "2022", "2023", "2024", "2025", "exam", "lab1", "lab2")]
    [string]$Module = "template",

    [string[]]$AppArgs = @(),

    [string]$JavaFile = ""
)

$ErrorActionPreference = "Stop"

# Pick a Spark 4.3-compatible JDK (Java 17 preferred to match all POMs & WSL2 OpenJDK 17; fallback to Java 21)
$jdkCandidates = @(
    (Get-ChildItem "$env:USERPROFILE\.jdks" -Directory -Filter "*17*" -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName),
    "C:\Program Files\Java\jdk-17",
    "C:\Program Files\Java\jdk-21",
    (Get-ChildItem "$env:USERPROFILE\.jdks" -Directory -Filter "*21*" -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName)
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

# Configure HADOOP_HOME for Windows Structured Streaming checkpointing if winutils.exe is installed
if (-not $env:HADOOP_HOME -and (Test-Path "C:\hadoop\bin\winutils.exe")) {
    $env:HADOOP_HOME = "C:\hadoop"
}
if ($env:HADOOP_HOME -and (Test-Path (Join-Path $env:HADOOP_HOME "bin"))) {
    $hadoopBin = Join-Path $env:HADOOP_HOME "bin"
    if (($env:PATH -split ';') -notcontains $hadoopBin) {
        $env:PATH = "$hadoopBin;$env:PATH"
    }
}

$sparkDir = $PSScriptRoot
$pomDir = $sparkDir
if ($JavaFile) {
    if (-not (Test-Path $JavaFile)) {
        throw "Java file not found: $JavaFile"
    }
    $resolvedFile = (Resolve-Path $JavaFile).Path
    $repoRoot = Split-Path $sparkDir -Parent

    $dir = Split-Path $resolvedFile -Parent
    $foundModule = $null
    while ($dir -and ($dir.Length -ge $repoRoot.Length)) {
        if (Test-Path (Join-Path $dir "pom.xml")) {
            $foundModule = $dir
            break
        }
        $dir = Split-Path $dir -Parent
    }
    if (-not $foundModule) {
        throw "Could not find pom.xml for $resolvedFile"
    }

    $content = Get-Content $resolvedFile -Raw
    $className = [System.IO.Path]::GetFileNameWithoutExtension($resolvedFile)
    if ($content -match '(?m)^\s*package\s+([\w\.]+)\s*;') {
        $MainClass = "$($Matches[1]).$className"
    } else {
        $MainClass = $className
    }

    if ($foundModule.StartsWith($sparkDir, [System.StringComparison]::OrdinalIgnoreCase)) {
        $pomDir = $sparkDir
    } else {
        $pomDir = $repoRoot
    }
    $modulePath = $foundModule
    $moduleDir = $foundModule.Substring($pomDir.Length).TrimStart('\', '/').Replace('\', '/')
} else {
    if (-not $MainClass) {
        throw "Provide -MainClass or -JavaFile."
    }
    $moduleDir = switch ($Module) {
        "exam"     { "spark-exam" }
        "practice" { "spark-practice" }
        "2022"     { "spark-practice/2022" }
        "2023"     { "spark-practice/2023" }
        "2024"     { "spark-practice/2024" }
        "2025"     { "spark-practice/2025" }
        "tutorial" { "spark-tutorial" }
        "lab1"     { "lab/lab1" }
        "lab2"     { "lab/lab2" }
        default    { "spark-lab-template" }
    }
    $modulePath = Join-Path $sparkDir $moduleDir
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

Push-Location $modulePath
try {
    & mvn -f (Join-Path $pomDir "pom.xml") -pl $moduleDir compile exec:exec "-Dexec.executable=$javaExe" "-Dexec.args=$execArgsStr"
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
} finally {
    Pop-Location
}
