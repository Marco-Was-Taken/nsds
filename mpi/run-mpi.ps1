param(
    [Parameter(Mandatory = $false, Position = 0)]
    [string]$CFile = "",

    [Parameter(Mandatory = $false)]
    [string]$Template = "",

    [Parameter(Mandatory = $false)]
    [string]$Lab1 = "",

    [Parameter(Mandatory = $false)]
    [string]$Practice = "",

    [Parameter(Mandatory = $false)]
    [int]$NumProcs = 4,

    [Parameter(Mandatory = $false)]
    [string[]]$AppArgs = @(),

    [Parameter(Mandatory = $false)]
    [AllowEmptyString()]
    [string]$AppArgsLine = "",

    [Parameter(Mandatory = $false)]
    [string]$CompilerFlags = "-Wall -Wextra -O2",

    [switch]$CompileOnly,

    [switch]$NoOversubscribe
)

$ErrorActionPreference = "Stop"

$mpiDir = $PSScriptRoot

function Resolve-NamedSource([string]$Name, [string]$SrcDir, [string]$Label) {
    $fileName = if ($Name.EndsWith(".c")) { $Name } else { "$Name.c" }
    $candidate = Join-Path $SrcDir $fileName
    if (-not (Test-Path $candidate)) {
        $matches = Get-ChildItem $SrcDir -Filter "*$Name*.c" -ErrorAction SilentlyContinue
        if ($matches.Count -eq 1) {
            $candidate = $matches[0].FullName
        } elseif ($matches.Count -gt 1) {
            $names = ($matches | ForEach-Object { $_.BaseName }) -join ", "
            throw "Ambiguous $Label '$Name'. Matches: $names"
        } else {
            throw "$Label '$Name' not found in $SrcDir"
        }
    }
    return $candidate
}

function Resolve-PracticeSource([string]$Name, [string]$PracticeRoot) {
    $normalized = $Name -replace '/', '\'
    $candidateDir = Join-Path $PracticeRoot $normalized
    if (Test-Path $candidateDir -PathType Container) {
        $srcDir = Join-Path $candidateDir "src"
        $searchDir = if (Test-Path $srcDir -PathType Container) { $srcDir } else { $candidateDir }
        $cFiles = @(Get-ChildItem $searchDir -Filter "*.c" -ErrorAction SilentlyContinue | Sort-Object Name)
        if ($cFiles.Count -eq 1) {
            return $cFiles[0].FullName
        } elseif ($cFiles.Count -gt 1) {
            $names = ($cFiles | ForEach-Object { "$normalized\$($_.BaseName)" }) -join ", "
            throw "Multiple C files in practice folder '$Name'. Specify one of: $names"
        } else {
            throw "No .c files found in practice folder: $searchDir"
        }
    }

    if ($normalized.Contains('\')) {
        $parts = $normalized -split '\\', 2
        $subDir = Join-Path $PracticeRoot $parts[0]
        if (Test-Path $subDir -PathType Container) {
            $srcSub = Join-Path $subDir "src"
            $searchDir = if (Test-Path $srcSub -PathType Container) { $srcSub } else { $subDir }
            return Resolve-NamedSource -Name $parts[1] -SrcDir $searchDir -Label "practice '$($parts[0])'"
        }
    }

    $exactName = if ($Name.EndsWith(".c")) { $Name } else { "$Name.c" }
    $exactRoot = Join-Path $PracticeRoot $exactName
    if (Test-Path $exactRoot -PathType Leaf) {
        return $exactRoot
    }

    $rootFound = @(Get-ChildItem $PracticeRoot -Filter "*$Name*.c" -ErrorAction SilentlyContinue)
    if ($rootFound.Count -eq 1) {
        return $rootFound[0].FullName
    }

    $nestedFound = @(Get-ChildItem $PracticeRoot -Recurse -Depth 2 -Filter "*$Name*.c" -ErrorAction SilentlyContinue)
    if ($nestedFound.Count -eq 1) {
        return $nestedFound[0].FullName
    } elseif ($nestedFound.Count -gt 1) {
        $names = ($nestedFound | ForEach-Object { $_.FullName.Substring($PracticeRoot.Length).TrimStart('\') }) -join ", "
        throw "Ambiguous practice target '$Name'. Matches: $names"
    }
    throw "Practice target '$Name' not found in $PracticeRoot"
}

# Resolve target .c file from -Template, -Lab1, -Practice, or -CFile
if ($Template -and -not $CFile) {
    $CFile = Resolve-NamedSource -Name $Template -SrcDir (Join-Path $mpiDir "mpi-lab-template\src") -Label "template"
} elseif ($Lab1 -and -not $CFile) {
    $CFile = Resolve-NamedSource -Name $Lab1 -SrcDir (Join-Path $mpiDir "lab\lab1\src") -Label "lab1 exercise"
} elseif ($Practice -and -not $CFile) {
    $CFile = Resolve-PracticeSource -Name $Practice -PracticeRoot (Join-Path $mpiDir "mpi-practice")
}

if (-not $CFile) {
    Write-Host "Usage:" -ForegroundColor Yellow
    Write-Host "  .\mpi\run-mpi.ps1 -CFile <path\to\file.c> [-NumProcs 4] [-AppArgs @('arg1','arg2')]"
    Write-Host "  .\mpi\run-mpi.ps1 -Template 01_hello_mpi [-NumProcs 4]"
    Write-Host "  .\mpi\run-mpi.ps1 -Lab1 monte_carlo [-NumProcs 4]"
    Write-Host "  .\mpi\run-mpi.ps1 -Practice 2025 [-NumProcs 4]"
    Write-Host ""
    Write-Host "Available templates:" -ForegroundColor Cyan
    Get-ChildItem (Join-Path $mpiDir "mpi-lab-template\src") -Filter "*.c" | Sort-Object Name | ForEach-Object {
        Write-Host "  - $($_.BaseName)"
    }
    Write-Host "Available Lab 1 exercises:" -ForegroundColor Cyan
    Get-ChildItem (Join-Path $mpiDir "lab\lab1\src") -Filter "*.c" -ErrorAction SilentlyContinue | Sort-Object Name | ForEach-Object {
        Write-Host "  - $($_.BaseName)"
    }
    Write-Host "Available practice exercises & past exams:" -ForegroundColor Cyan
    $practiceRoot = Join-Path $mpiDir "mpi-practice"
    Get-ChildItem $practiceRoot -Filter "*.c" -ErrorAction SilentlyContinue | Sort-Object Name | ForEach-Object {
        Write-Host "  - $($_.BaseName)"
    }
    Get-ChildItem $practiceRoot -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -ne "bin" } | Sort-Object Name | ForEach-Object {
        $dirName = $_.Name
        Get-ChildItem $_.FullName -Recurse -Depth 1 -Filter "*.c" -ErrorAction SilentlyContinue | Sort-Object Name | ForEach-Object {
            Write-Host "  - $dirName\$($_.BaseName)"
        }
    }
    exit 1
}

if (-not (Test-Path $CFile)) {
    throw "C source file not found: $CFile"
}

$resolvedWinPath = (Resolve-Path $CFile).Path
$fileNameNoExt = [System.IO.Path]::GetFileNameWithoutExtension($resolvedWinPath)
$parentDir = Split-Path $resolvedWinPath -Parent

# Place compiled binary in ../bin if source is inside a src/ folder, else ./bin
if ((Split-Path $parentDir -Leaf) -ieq "src") {
    $binDir = Join-Path (Split-Path $parentDir -Parent) "bin"
} else {
    $binDir = Join-Path $parentDir "bin"
}
New-Item -ItemType Directory -Force -Path $binDir | Out-Null
$outWinPath = Join-Path $binDir $fileNameNoExt

function Convert-ToWslPath([string]$WinPath) {
    if ($WinPath -match '^([A-Za-z]):\\(.*)$') {
        $drive = $Matches[1].ToLower()
        $rest = $Matches[2] -replace '\\', '/'
        return "/mnt/$drive/$rest"
    }
    throw "Unsupported Windows path for WSL conversion: $WinPath"
}

function Escape-BashArg([string]$Arg) {
    return "'" + ($Arg -replace "'", "'\\''") + "'"
}

$wslSrc = Convert-ToWslPath $resolvedWinPath
$wslBin = Convert-ToWslPath $outWinPath
$wslWorkDir = Convert-ToWslPath $parentDir

$compileCmd = "mpicc $CompilerFlags -o $(Escape-BashArg $wslBin) $(Escape-BashArg $wslSrc) -lm"
Write-Host "[MPI Compile] $compileCmd" -ForegroundColor Cyan

& wsl bash -c $compileCmd
if ($LASTEXITCODE -ne 0) {
    Write-Error "Compilation failed with exit code $LASTEXITCODE"
    exit $LASTEXITCODE
}

if ($CompileOnly) {
    Write-Host "[MPI Compile] Binary ready: $outWinPath" -ForegroundColor Green
    exit 0
}

$oversubFlag = if ($NoOversubscribe) { "" } else { "--oversubscribe " }
$allAppArgs = @($AppArgs)
if (-not [string]::IsNullOrWhiteSpace($AppArgsLine)) {
    $allAppArgs += ($AppArgsLine.Trim() -split '\s+')
}
$escapedAppArgs = ""
if ($allAppArgs.Count -gt 0) {
    $escapedAppArgs = " " + (($allAppArgs | ForEach-Object { Escape-BashArg $_ }) -join " ")
}

$displayArgs = if ($allAppArgs.Count -gt 0) { " " + ($allAppArgs -join " ") } else { "" }
$runCmd = "cd $(Escape-BashArg $wslWorkDir) && mpirun ${oversubFlag}-np $NumProcs $(Escape-BashArg $wslBin)$escapedAppArgs"
Write-Host "[MPI Run]     mpirun ${oversubFlag}-np $NumProcs $fileNameNoExt$displayArgs" -ForegroundColor Green
Write-Host ("-" * 60) -ForegroundColor DarkGray

& wsl bash -c $runCmd
exit $LASTEXITCODE
