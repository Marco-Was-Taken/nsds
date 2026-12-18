param(
    [Parameter(Mandatory = $false, Position = 0)]
    [ValidateSet("build", "run", "clean", "cooja", "ssh", "vm-start", "vm-stop", "vm-status")]
    [string]$Action = "run",

    [Parameter(Mandatory = $false)]
    [ValidateSet("wsl", "vm")]
    [string]$Runner = "wsl",

    [Parameter(Mandatory = $false)]
    [string]$ProjectDir = "",

    [Parameter(Mandatory = $false)]
    [string]$CFile = "",

    [Parameter(Mandatory = $false)]
    [string]$Target = "native",

    [Parameter(Mandatory = $false)]
    [string]$VmName = "",

    [Parameter(Mandatory = $false)]
    [string]$SshHost = "127.0.0.1",

    [Parameter(Mandatory = $false)]
    [int]$SshPort = 2222,

    [Parameter(Mandatory = $false)]
    [string]$SshUser = "user",

    [switch]$ExternalWindow
)

$ErrorActionPreference = "Stop"

$contikiRoot = $PSScriptRoot
$vboxManage = "C:\Program Files\Oracle\VirtualBox\VBoxManage.exe"

function Resolve-ContikiVmName([string]$ExplicitName) {
    if (-not [string]::IsNullOrWhiteSpace($ExplicitName)) {
        return $ExplicitName
    }
    if (-not (Test-Path $vboxManage)) {
        throw "VirtualBox non trovato in $vboxManage"
    }
    $vms = & $vboxManage list vms 2>$null
    foreach ($line in $vms) {
        if ($line -match '^"([^"]*Contiki[^"]*)"') {
            return $Matches[1]
        }
    }
    throw "Nessuna VM Contiki-NG trovata in VirtualBox. Specifica -VmName oppure importa l'appliance (.ova)."
}

function Convert-ToWslPath([string]$WinPath) {
    if ($WinPath -match '^([A-Za-z]):\\(.*)$') {
        $drive = $Matches[1].ToLower()
        $rest = $Matches[2] -replace '\\', '/'
        return "/mnt/$drive/$rest"
    }
    throw "Percorso Windows non supportato per WSL: $WinPath"
}

function Convert-ToVmSharedPath([string]$WinPath) {
    $resolvedRoot = (Resolve-Path $contikiRoot).Path.TrimEnd('\')
    $resolvedTarget = (Resolve-Path $WinPath).Path.TrimEnd('\')
    if ($resolvedTarget -ieq $resolvedRoot) {
        return "~/contiki-ng"
    }
    if ($resolvedTarget.StartsWith($resolvedRoot + "\", [System.StringComparison]::OrdinalIgnoreCase)) {
        $rel = $resolvedTarget.Substring($resolvedRoot.Length + 1) -replace '\\', '/'
        return "~/contiki-ng/$rel"
    }
    throw "Il percorso '$resolvedTarget' deve trovarsi dentro '$resolvedRoot' per essere condiviso con la VM."
}

function Escape-BashArg([string]$Arg) {
    return "'" + ($Arg -replace "'", "'\\''") + "'"
}

function Resolve-ProjectContext {
    $dir = $ProjectDir
    $binaryBase = ""

    if (-not [string]::IsNullOrWhiteSpace($CFile)) {
        if (-not (Test-Path $CFile)) {
            throw "File sorgente non trovato: $CFile"
        }
        $resolvedC = (Resolve-Path $CFile).Path
        $binaryBase = [System.IO.Path]::GetFileNameWithoutExtension($resolvedC)
        if ([string]::IsNullOrWhiteSpace($dir)) {
            $cursor = Split-Path $resolvedC -Parent
            while ($cursor -and -not (Test-Path (Join-Path $cursor "Makefile"))) {
                $parent = Split-Path $cursor -Parent
                if ($parent -eq $cursor) { break }
                $cursor = $parent
            }
            $dir = $cursor
        }
    }

    if ([string]::IsNullOrWhiteSpace($dir)) {
        $dir = Join-Path $contikiRoot "contiki-ng-exam"
    }
    if (-not (Test-Path (Join-Path $dir "Makefile"))) {
        throw "Makefile non trovato in: $dir"
    }
    $resolvedDir = (Resolve-Path $dir).Path
    return @{
        Dir = $resolvedDir
        BinaryBase = $binaryBase
    }
}

# Gestione lifecycle VM
switch ($Action) {
    "vm-status" {
        $name = Resolve-ContikiVmName $VmName
        Write-Host "[VM] Stato di '$name':" -ForegroundColor Cyan
        & $vboxManage showvminfo $name | Select-String -Pattern "Name:|State:|Guest OS:|Memory size:|NIC 1:|Shared folders:"
        exit 0
    }
    "vm-start" {
        $name = Resolve-ContikiVmName $VmName
        $running = & $vboxManage list runningvms 2>$null | Where-Object { $_ -match ('^"' + [regex]::Escape($name) + '"') }
        if ($running) {
            Write-Host "[VM] '$name' è già in esecuzione." -ForegroundColor Green
            exit 0
        }
        Write-Host "[VM] Avvio di '$name'..." -ForegroundColor Cyan
        & $vboxManage startvm $name --type gui
        exit $LASTEXITCODE
    }
    "vm-stop" {
        $name = Resolve-ContikiVmName $VmName
        Write-Host "[VM] Spegnimento ACPI di '$name'..." -ForegroundColor Yellow
        & $vboxManage controlvm $name acpipowerbutton
        exit $LASTEXITCODE
    }
    "ssh" {
        Write-Host "[SSH] Connessione a $SshUser@${SshHost}:$SshPort..." -ForegroundColor Cyan
        & ssh -p $SshPort -o StrictHostKeyChecking=accept-new "$SshUser@$SshHost"
        exit $LASTEXITCODE
    }
    "cooja" {
        Write-Host "[COOJA] Avvio di COOJA nella VM ($SshUser@${SshHost}:$SshPort, DISPLAY=:0)..." -ForegroundColor Cyan
        & ssh -p $SshPort -o StrictHostKeyChecking=accept-new "$SshUser@$SshHost" "cd ~/contiki-ng/nsds-contiki-ng/tools/cooja && DISPLAY=:0 ant run"
        exit $LASTEXITCODE
    }
}

$ctx = Resolve-ProjectContext
$projDir = $ctx.Dir
$binBase = $ctx.BinaryBase

if ($Runner -eq "wsl") {
    if ($Target -ne "native" -and $Action -ne "clean") {
        Write-Warning "In WSL2 Ubuntu 24.04 è consigliato solo TARGET=native; per TARGET=$Target usa -Runner vm."
    }
    $wslDir = Convert-ToWslPath $projDir

    if ($Action -eq "clean") {
        Write-Host "[WSL2 Clean] make -C $wslDir TARGET=$Target clean" -ForegroundColor Yellow
        & wsl make -C $wslDir "TARGET=$Target" clean
        exit $LASTEXITCODE
    }

    Write-Host "[WSL2 Build] make -C $wslDir -j8 TARGET=$Target" -ForegroundColor Cyan
    & wsl bash -c "make -C $(Escape-BashArg $wslDir) -j`$(nproc) TARGET=$(Escape-BashArg $Target)"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    if ($Target -eq "native") {
        $binPath = ""
        if ($binBase -and (Test-Path (Join-Path $projDir "$binBase.native"))) {
            $binPath = "$binBase.native"
        } else {
            $natives = Get-ChildItem $projDir -Filter "*.native" -ErrorAction SilentlyContinue
            if ($natives.Count -eq 1) {
                $binPath = $natives[0].Name
            } elseif ($Action -eq "run" -and $natives.Count -gt 1) {
                $names = ($natives | ForEach-Object { $_.Name }) -join ", "
                throw "Più binari .native trovati ($names). Passa -CFile per scegliere quale eseguire."
            } elseif ($Action -eq "run") {
                throw "Nessun binario .native generato in $projDir"
            }
        }
        if ($binPath) {
            & wsl ln -sf "$wslDir/$binPath" /tmp/contiki-current.native
        }
    }

    if ($Action -eq "run") {
        if ($Target -ne "native") {
            Write-Host "[WSL2 Build] Compilazione completata per TARGET=$Target." -ForegroundColor Green
            exit 0
        }
        if ($ExternalWindow) {
            Write-Host "[WSL2 Run]   Avvio finestra WSL esterna per ./$binPath" -ForegroundColor Green
            $script = "cd $(Escape-BashArg $wslDir) && echo '[Contiki-NG WSL2] ./$binPath (Ctrl+C per terminare)' && echo '------------------------------------------------------------' && trap 'true' INT; ./$(Escape-BashArg $binPath); echo ''; read -rp 'Premi Invio per chiudere...'"
            $b64 = [Convert]::ToBase64String([System.Text.Encoding]::UTF8.GetBytes($script))
            Start-Process -FilePath "wsl.exe" -ArgumentList @("bash", "-c", "`"eval `$(echo $b64 | base64 -d)`"")
            exit 0
        }
        Write-Host "[WSL2 Run]   ./$binPath (Ctrl+C per terminare)" -ForegroundColor Green
        Write-Host ("-" * 60) -ForegroundColor DarkGray
        & wsl bash -c "cd $(Escape-BashArg $wslDir) && ./$(Escape-BashArg $binPath)"
        exit $LASTEXITCODE
    }
} elseif ($Runner -eq "vm") {
    $vmDir = Convert-ToVmSharedPath $projDir
    if ($Action -eq "clean") {
        Write-Host "[VM Clean] make -C $vmDir TARGET=$Target clean" -ForegroundColor Yellow
        & ssh -p $SshPort -o StrictHostKeyChecking=accept-new "$SshUser@$SshHost" "cd $vmDir && make TARGET=$Target clean"
        exit $LASTEXITCODE
    }

    Write-Host "[VM Build] make -C $vmDir TARGET=$Target" -ForegroundColor Cyan
    & ssh -p $SshPort -o StrictHostKeyChecking=accept-new "$SshUser@$SshHost" "cd $vmDir && make -j`$(nproc) TARGET=$Target"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    if ($Action -eq "run" -and $Target -eq "native") {
        $binName = if ($binBase -and (Test-Path (Join-Path $projDir "$binBase.native"))) { "$binBase.native" } else { "" }
        if (-not $binName) {
            $natives = Get-ChildItem $projDir -Filter "*.native" -ErrorAction SilentlyContinue
            if ($natives.Count -eq 1) { $binName = $natives[0].Name }
        }
        if (-not $binName) {
            throw "Impossibile determinare il binario .native da eseguire in $projDir"
        }
        Write-Host "[VM Run]   ./$binName (Ctrl+C per terminare)" -ForegroundColor Green
        & ssh -t -p $SshPort -o StrictHostKeyChecking=accept-new "$SshUser@$SshHost" "cd $vmDir && ./$binName"
        exit $LASTEXITCODE
    }
}
