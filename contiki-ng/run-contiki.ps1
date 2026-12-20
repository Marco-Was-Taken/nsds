param(
    [Parameter(Mandatory = $false, Position = 0)]
    [ValidateSet(
        "cooja-run", "cooja-new", "cooja",
        "native", "run", "build", "clean",
        "mqtt-connect", "mqtt-sub", "mqtt-status",
        "exam-pack",
        "ssh", "vm-start", "vm-stop", "vm-status"
    )]
    [string]$Action = "cooja-run",

    [Parameter(Mandatory = $false)]
    [ValidateSet("wsl", "vm")]
    [string]$Runner = "wsl",

    [Parameter(Mandatory = $false)]
    [string]$ProjectDir = "",

    [Parameter(Mandatory = $false)]
    [string]$CFile = "",

    [Parameter(Mandatory = $false)]
    [string]$CscFile = "",

    [Parameter(Mandatory = $false)]
    [string]$Target = "native",

    # Parametri simulazione COOJA (cooja-new / cooja-run)
    [Parameter(Mandatory = $false)]
    [ValidateSet("star", "tree", "mqtt")]
    [string]$Topo = "star",

    [Parameter(Mandatory = $false)]
    [ValidateSet("cooja", "sky")]
    [string]$Mote = "cooja",

    [Parameter(Mandatory = $false)]
    [int]$Clients = 2,

    [Parameter(Mandatory = $false)]
    [string]$ServerFile = "",

    [Parameter(Mandatory = $false)]
    [string]$ClientFile = "",

    [Parameter(Mandatory = $false)]
    [string]$Ratio = "1.0",

    [Parameter(Mandatory = $false)]
    [string]$Range = "50.0",

    [Parameter(Mandatory = $false)]
    [string]$Speed = "",

    [Parameter(Mandatory = $false)]
    [string]$Seed = "",

    [Parameter(Mandatory = $false)]
    [string]$OutCsc = "",

    [Parameter(Mandatory = $false)]
    [string]$Title = "",

    [switch]$Open,

    # Parametri MQTT / Packaging
    [Parameter(Mandatory = $false)]
    [string]$Topic = "#",

    [Parameter(Mandatory = $false)]
    [int]$Port = 60001,

    [Parameter(Mandatory = $false)]
    [string]$Group = "",

    [Parameter(Mandatory = $false)]
    [ValidateSet("gui", "clean", "nobuild", "nogui")]
    [string]$SimMode = "gui",

    [switch]$NoBuild,
    [switch]$Clean,
    [switch]$NoGui,
    [switch]$Strict,
    [switch]$CleanOnly,
    [switch]$DryRun,

    # Parametri VM VirtualBox & SSH
    [Parameter(Mandatory = $false)]
    [string]$VmName = "",

    [Parameter(Mandatory = $false)]
    [string]$SshHost = "127.0.0.1",

    [Parameter(Mandatory = $false)]
    [int]$SshPort = 2222,

    [Parameter(Mandatory = $false)]
    [string]$SshUser = "user",

    [switch]$ExternalWindow,
    [switch]$Sudo
)

$ErrorActionPreference = "Stop"

$contikiRoot = (Resolve-Path $PSScriptRoot).Path.TrimEnd('\')
$scriptsDir  = Join-Path $contikiRoot "scripts"
$defaultExam = Join-Path $contikiRoot "contiki-ng-exam"
$vboxManage  = "C:\Program Files\Oracle\VirtualBox\VBoxManage.exe"

function Resolve-ContikiVmName([string]$ExplicitName) {
    if (-not [string]::IsNullOrWhiteSpace($ExplicitName)) { return $ExplicitName }
    if (-not (Test-Path $vboxManage)) { throw "VirtualBox non trovato in $vboxManage" }
    $vms = & $vboxManage list vms 2>$null
    foreach ($line in $vms) {
        if ($line -match '^"([^"]*Contiki[^"]*)"') { return $Matches[1] }
    }
    throw "Nessuna VM Contiki-NG trovata in VirtualBox. Specifica -VmName."
}

function Convert-ToWslPath([string]$WinPath) {
    $resolved = if (Test-Path $WinPath) { (Resolve-Path $WinPath).Path } else { $WinPath }
    if ($resolved -match '^([A-Za-z]):\\(.*)$') {
        return "/mnt/$($Matches[1].ToLower())/$($Matches[2] -replace '\\', '/')"
    }
    throw "Percorso Windows non supportato per WSL: $WinPath"
}

function Test-UnderContikiRoot([string]$WinPath) {
    if ([string]::IsNullOrWhiteSpace($WinPath)) { return $false }
    $norm = (Resolve-Path $WinPath).Path.TrimEnd('\')
    return ($norm -ieq $contikiRoot) -or $norm.StartsWith($contikiRoot + "\", [System.StringComparison]::OrdinalIgnoreCase)
}

function Convert-ToVmSharedPath([string]$WinPath) {
    $vmRoot = "/home/$SshUser/contiki-ng"
    $resolvedTarget = (Resolve-Path $WinPath).Path.TrimEnd('\')
    if ($resolvedTarget -ieq $contikiRoot) { return $vmRoot }
    if ($resolvedTarget.StartsWith($contikiRoot + "\", [System.StringComparison]::OrdinalIgnoreCase)) {
        $rel = $resolvedTarget.Substring($contikiRoot.Length + 1) -replace '\\', '/'
        return "$vmRoot/$rel"
    }
    throw "Il percorso '$resolvedTarget' deve trovarsi dentro '$contikiRoot' per essere condiviso con la VM."
}

function Escape-BashArg([string]$Arg) {
    return "'" + ($Arg -replace "'", "'\''") + "'"
}

function Join-BashCmd([string[]]$Parts) {
    return (($Parts | ForEach-Object { Escape-BashArg $_ }) -join ' ')
}

function Test-TcpPort([string]$HostName, [int]$PortNum, [int]$TimeoutMs = 800) {
    $client = $null
    try {
        $client = New-Object System.Net.Sockets.TcpClient
        $iar = $client.BeginConnect($HostName, $PortNum, $null, $null)
        if (-not $iar.AsyncWaitHandle.WaitOne($TimeoutMs, $false)) { return $false }
        $client.EndConnect($iar)
        return $true
    } catch {
        return $false
    } finally {
        if ($client) { $client.Dispose() }
    }
}

function Ensure-VmSshReady {
    if (Test-TcpPort $SshHost $SshPort 800) { return }
    if ($SshHost -eq "127.0.0.1" -or $SshHost -eq "localhost") {
        $name = Resolve-ContikiVmName $VmName
        $running = & $vboxManage list runningvms 2>$null | Where-Object { $_ -match ('^"' + [regex]::Escape($name) + '"') }
        if (-not $running) {
            Write-Host "[VM] '$name' spenta: avvio automatico in corso..." -ForegroundColor Cyan
            & $vboxManage startvm $name --type gui
            if ($LASTEXITCODE -ne 0) { throw "Errore avvio VM '$name'" }
        }
        Write-Host "[VM] Attesa avvio SSH su ${SshHost}:${SshPort}..." -ForegroundColor Cyan
        for ($i = 0; $i -lt 30; $i++) {
            if (Test-TcpPort $SshHost $SshPort 1000) {
                Start-Sleep -Seconds 2
                return
            }
            Start-Sleep -Seconds 2
        }
    }
    throw "SSH su ${SshHost}:${SshPort} non raggiungibile. Verifica che la VM sia avviata."
}

function Ensure-VmX11Ready {
    & ssh -p $SshPort -o StrictHostKeyChecking=accept-new -o BatchMode=yes "$SshUser@$SshHost" `
        "if command -v xset >/dev/null 2>&1 && ! DISPLAY=:0 xset q >/dev/null 2>&1; then exit 42; fi"
    if ($LASTEXITCODE -eq 42) {
        Write-Host "[VM] DISPLAY=:0 non attivo (schermata di login Ubuntu nella finestra VirtualBox)." -ForegroundColor Yellow
        if ([Environment]::UserInteractive) {
            Write-Host "[VM] Fai login grafico nella VM (user / user), poi premi Invio qui..." -ForegroundColor Yellow
            [void](Read-Host)
        } else {
            throw "DISPLAY=:0 non attivo nella VM: effettua il login grafico (user / user)."
        }
    }
}

function Resolve-InputPath([string]$RawPath) {
    if ([string]::IsNullOrWhiteSpace($RawPath)) { return "" }
    if ($RawPath -match '^\$[A-Za-z0-9_]+\$$' -or $RawPath -match '^\$\{') { return "" }
    if (Test-Path $RawPath) { return (Resolve-Path $RawPath).Path }
    $underContiki = Join-Path $contikiRoot $RawPath
    if (Test-Path $underContiki) { return (Resolve-Path $underContiki).Path }
    return $RawPath
}

function Find-ParentWithMakefile([string]$StartDir) {
    $cursor = $StartDir
    while ($cursor -and -not (Test-Path (Join-Path $cursor "Makefile"))) {
        $parent = Split-Path $cursor -Parent
        if ([string]::IsNullOrWhiteSpace($parent) -or $parent -eq $cursor) { return "" }
        $cursor = $parent
    }
    if ($cursor -and (Test-Path (Join-Path $cursor "Makefile"))) { return $cursor }
    return ""
}

function Resolve-ProjectContext([switch]$RequireMakefile, [switch]$RequireContikiRoot) {
    $dirInput = Resolve-InputPath $ProjectDir
    $cInput   = Resolve-InputPath $CFile
    $cscRaw   = $CscFile
    $cscInput = ""
    $binaryBase = ""

    # Se -CFile punta a un .csc (file aperto in editor), trattalo come -CscFile
    if ([string]::IsNullOrWhiteSpace($cscRaw) -and $cInput -and $cInput.EndsWith(".csc", [System.StringComparison]::OrdinalIgnoreCase)) {
        $cscRaw = $cInput
        $cInput = ""
    }

    # Risolvi la directory da -CFile se -ProjectDir non e' esplicito
    if (-not $dirInput -and $cInput -and (Test-Path $cInput)) {
        $cInput = (Resolve-Path $cInput).Path
        $ext = [System.IO.Path]::GetExtension($cInput).ToLowerInvariant()
        if ($ext -eq ".c") {
            $binaryBase = [System.IO.Path]::GetFileNameWithoutExtension($cInput)
        }
        $parentDir = if (Test-Path $cInput -PathType Container) { $cInput } else { Split-Path $cInput -Parent }
        $mkDir = Find-ParentWithMakefile $parentDir
        $dirInput = if ($mkDir) { $mkDir } else { $parentDir }
    } elseif ($cInput -and (Test-Path $cInput)) {
        $cInput = (Resolve-Path $cInput).Path
        if ([System.IO.Path]::GetExtension($cInput).ToLowerInvariant() -eq ".c") {
            $binaryBase = [System.IO.Path]::GetFileNameWithoutExtension($cInput)
        }
    }

    # Risolvi -CscFile (supporta path assoluto, relativo a repo/contiki-ng, o relativo a ProjectDir!)
    if (-not [string]::IsNullOrWhiteSpace($cscRaw) -and -not ($cscRaw -match '^\$\{')) {
        $candidate = Resolve-InputPath $cscRaw
        if (Test-Path $candidate -PathType Leaf) {
            $cscInput = (Resolve-Path $candidate).Path
        } elseif ($dirInput -and (Test-Path (Join-Path $dirInput $cscRaw) -PathType Leaf)) {
            $cscInput = (Resolve-Path (Join-Path $dirInput $cscRaw)).Path
        } else {
            throw "File simulazione .csc non trovato: $cscRaw"
        }
        if (-not $dirInput) {
            $cscDir = Split-Path $cscInput -Parent
            $mkDir = Find-ParentWithMakefile $cscDir
            $dirInput = if ($mkDir) { $mkDir } else { $cscDir }
        }
    }

    # Fallback sicuro a contiki-ng-exam se non e' stato aperto un file dentro contiki-ng
    if ([string]::IsNullOrWhiteSpace($dirInput) -or (-not (Test-Path $dirInput -PathType Container))) {
        $dirInput = $defaultExam
    } elseif ($RequireContikiRoot -and -not (Test-UnderContikiRoot $dirInput)) {
        Write-Host "[INFO] Il file aperto non e' in contiki-ng/: uso la cartella di default contiki-ng-exam." -ForegroundColor Yellow
        $dirInput = $defaultExam
        $cscInput = ""
        $binaryBase = ""
    }

    $resolvedDir = (Resolve-Path $dirInput).Path
    if ($RequireMakefile -and -not (Test-Path (Join-Path $resolvedDir "Makefile"))) {
        throw "Makefile non trovato in: $resolvedDir"
    }

    return @{
        Dir        = $resolvedDir
        BinaryBase = $binaryBase
        CscFile    = $cscInput
    }
}

function Invoke-CoojaRun([string]$ProjDirPath, [string]$CscFilePath) {
    $vmDir = Convert-ToVmSharedPath $ProjDirPath
    $runTarget = if ($Target -eq "native") { "auto" } else { $Target }

    $cmdArgs = @("bash", "/home/$SshUser/contiki-ng/scripts/cooja-run.sh", "-d", $vmDir, "-t", $runTarget)
    if ($CscFilePath) {
        $cmdArgs += @("-c", (Convert-ToVmSharedPath $CscFilePath))
    }
    if ($NoBuild -or $SimMode -eq "nobuild") { $cmdArgs += "--no-build" }
    if ($Clean -or $SimMode -eq "clean")     { $cmdArgs += "--clean" }
    $useNoGui = $NoGui -or ($SimMode -eq "nogui")
    if ($useNoGui) { $cmdArgs += "--nogui" }
    if (-not [string]::IsNullOrWhiteSpace($Seed)) { $cmdArgs += @("--seed", $Seed) }

    $bashLine = Join-BashCmd $cmdArgs
    if ($DryRun) {
        Write-Host "[DRY-RUN][vm] ssh -t -p $SshPort $SshUser@$SshHost $bashLine"
        exit 0
    }
    Ensure-VmSshReady
    if (-not $useNoGui) { Ensure-VmX11Ready }
    Write-Host "[COOJA] Avvio simulazione nella VM ($vmDir)..." -ForegroundColor Cyan
    & ssh -t -p $SshPort -o StrictHostKeyChecking=accept-new "$SshUser@$SshHost" $bashLine
    exit $LASTEXITCODE
}

# ------------------------------------------------------------------------------
# 1. Gestione VM / SSH
# ------------------------------------------------------------------------------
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
            Write-Host "[VM] '$name' e' gia' in esecuzione." -ForegroundColor Green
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
        if ($DryRun) {
            Write-Host "[DRY-RUN] ssh -p $SshPort $SshUser@$SshHost"
            exit 0
        }
        Ensure-VmSshReady
        Write-Host "[SSH] Connessione a $SshUser@${SshHost}:$SshPort..." -ForegroundColor Cyan
        & ssh -p $SshPort -o StrictHostKeyChecking=accept-new "$SshUser@$SshHost"
        exit $LASTEXITCODE
    }
    "cooja" {
        $hasTarget = (-not [string]::IsNullOrWhiteSpace($CscFile)) -or (-not [string]::IsNullOrWhiteSpace($ProjectDir)) -or (-not [string]::IsNullOrWhiteSpace($CFile))
        if (-not $hasTarget) {
            if ($DryRun) {
                Write-Host "[DRY-RUN] ssh -t -p $SshPort $SshUser@$SshHost bash /home/$SshUser/contiki-ng/scripts/cooja-run.sh --no-sim"
                exit 0
            }
            Ensure-VmSshReady
            Ensure-VmX11Ready
            Write-Host "[COOJA] Avvio COOJA vuoto nella VM..." -ForegroundColor Cyan
            & ssh -t -p $SshPort -o StrictHostKeyChecking=accept-new "$SshUser@$SshHost" "bash /home/$SshUser/contiki-ng/scripts/cooja-run.sh --no-sim"
            exit $LASTEXITCODE
        }
        $Action = "cooja-run"
    }
}

# ------------------------------------------------------------------------------
# 2. Azioni COOJA / MQTT / Exam Pack
# ------------------------------------------------------------------------------
switch ($Action) {
    "cooja-new" {
        $ctx = Resolve-ProjectContext -RequireContikiRoot
        $projDir = $ctx.Dir

        $effectiveOut = $OutCsc
        if ([string]::IsNullOrWhiteSpace($effectiveOut)) {
            if ($Topo -eq "mqtt")     { $effectiveOut = "mqtt-border-$Mote.csc" }
            elseif ($Mote -eq "sky")  { $effectiveOut = "sim-sky.csc" }
            else                      { $effectiveOut = "rpl-udp-cooja.csc" }
        }

        $targetDir  = if ($Runner -eq "vm") { Convert-ToVmSharedPath $projDir } else { Convert-ToWslPath $projDir }
        $scriptPath = if ($Runner -eq "vm") { "/home/$SshUser/contiki-ng/scripts/cooja-new-sim.sh" } else { Convert-ToWslPath (Join-Path $scriptsDir "cooja-new-sim.sh") }

        $cmdArgs = @("bash", $scriptPath, "-d", $targetDir, "-t", $Topo, "-m", $Mote, "-n", "$Clients", "-r", $Ratio, "--range", $Range, "-o", $effectiveOut)
        if (-not [string]::IsNullOrWhiteSpace($ServerFile)) { $cmdArgs += @("-s", $ServerFile) }
        if (-not [string]::IsNullOrWhiteSpace($ClientFile)) { $cmdArgs += @("-c", $ClientFile) }
        if (-not [string]::IsNullOrWhiteSpace($Speed))      { $cmdArgs += @("--speed", $Speed) }
        if (-not [string]::IsNullOrWhiteSpace($Seed))       { $cmdArgs += @("--seed", $Seed) }
        if (-not [string]::IsNullOrWhiteSpace($Title))      { $cmdArgs += @("--title", $Title) }

        $bashLine = Join-BashCmd $cmdArgs
        if ($DryRun) {
            Write-Host "[DRY-RUN][$Runner] $bashLine"
            if ($Open) {
                $vmDir = Convert-ToVmSharedPath $projDir
                Write-Host "[DRY-RUN][vm] ssh -t -p $SshPort $SshUser@$SshHost bash /home/$SshUser/contiki-ng/scripts/cooja-run.sh -d '$vmDir' -c '$vmDir/$effectiveOut'"
            }
            exit 0
        }

        if ($Runner -eq "vm") {
            Ensure-VmSshReady
            & ssh -p $SshPort -o StrictHostKeyChecking=accept-new "$SshUser@$SshHost" $bashLine
        } else {
            & wsl bash -c $bashLine
        }
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

        if ($Open) {
            $generatedCsc = Join-Path $projDir $effectiveOut
            Invoke-CoojaRun $projDir $generatedCsc
        }
        exit 0
    }

    "cooja-run" {
        $ctx = Resolve-ProjectContext -RequireContikiRoot
        Invoke-CoojaRun $ctx.Dir $ctx.CscFile
    }

    "mqtt-status" {
        $bashLine = "bash /home/$SshUser/contiki-ng/scripts/cooja-mqtt-setup.sh --status -p $Port"
        if ($DryRun) {
            Write-Host "[DRY-RUN][vm] ssh -p $SshPort $SshUser@$SshHost $bashLine"
            exit 0
        }
        Ensure-VmSshReady
        & ssh -p $SshPort -o StrictHostKeyChecking=accept-new "$SshUser@$SshHost" $bashLine
        exit $LASTEXITCODE
    }

    "mqtt-connect" {
        $bashLine = "bash /home/$SshUser/contiki-ng/scripts/cooja-mqtt-setup.sh --connect -p $Port"
        if ($DryRun) {
            Write-Host "[DRY-RUN][vm] ssh -t -p $SshPort $SshUser@$SshHost $bashLine"
            exit 0
        }
        Ensure-VmSshReady
        & ssh -t -p $SshPort -o StrictHostKeyChecking=accept-new "$SshUser@$SshHost" $bashLine
        exit $LASTEXITCODE
    }

    "mqtt-sub" {
        $bashLine = Join-BashCmd @("bash", "/home/$SshUser/contiki-ng/scripts/cooja-mqtt-setup.sh", "--sub", $Topic)
        if ($DryRun) {
            Write-Host "[DRY-RUN][vm] ssh -t -p $SshPort $SshUser@$SshHost $bashLine"
            exit 0
        }
        Ensure-VmSshReady
        & ssh -t -p $SshPort -o StrictHostKeyChecking=accept-new "$SshUser@$SshHost" $bashLine
        exit $LASTEXITCODE
    }

    "exam-pack" {
        $ctx = Resolve-ProjectContext -RequireContikiRoot
        $projDir = $ctx.Dir
        $targetDir  = if ($Runner -eq "vm") { Convert-ToVmSharedPath $projDir } else { Convert-ToWslPath $projDir }
        $scriptPath = if ($Runner -eq "vm") { "/home/$SshUser/contiki-ng/scripts/exam-pack.sh" } else { Convert-ToWslPath (Join-Path $scriptsDir "exam-pack.sh") }

        $cmdArgs = @("bash", $scriptPath, "-d", $targetDir)
        if (-not [string]::IsNullOrWhiteSpace($Group) -and $Group -ne "XX") { $cmdArgs += @("-g", $Group) }
        if ($CleanOnly) { $cmdArgs += "--clean-only" }
        if ($Strict)    { $cmdArgs += "--strict" }

        $bashLine = Join-BashCmd $cmdArgs
        if ($DryRun) {
            Write-Host "[DRY-RUN][$Runner] $bashLine"
            exit 0
        }
        if ($Runner -eq "vm") {
            Ensure-VmSshReady
            & ssh -p $SshPort -o StrictHostKeyChecking=accept-new "$SshUser@$SshHost" $bashLine
        } else {
            & wsl bash -c $bashLine
        }
        exit $LASTEXITCODE
    }
}

# ------------------------------------------------------------------------------
# 3. Azioni native / cross-compile (native / build / run / clean)
# ------------------------------------------------------------------------------
if ($Action -eq "native") {
    $Action = "run"
    $Runner = "wsl"
    $Target = "native"
}

$ctx = Resolve-ProjectContext -RequireMakefile -RequireContikiRoot:($Runner -eq "vm")
$projDir = $ctx.Dir
$binBase = $ctx.BinaryBase

$makeGoal = ""
if ($binBase -and $Target -eq "native") {
    $makeGoal = "$binBase.native"
}

if ($Runner -eq "wsl") {
    $wslDir = Convert-ToWslPath $projDir

    if ($Action -eq "clean") {
        Write-Host "[WSL2 Clean] make -C $wslDir TARGET=$Target clean" -ForegroundColor Yellow
        if ($DryRun) { exit 0 }
        & wsl make -C $wslDir "TARGET=$Target" clean
        exit $LASTEXITCODE
    }

    $goalSuffix = if ($makeGoal) { " $makeGoal" } else { "" }
    Write-Host "[WSL2 Build] make -C $wslDir TARGET=$Target$goalSuffix" -ForegroundColor Cyan
    if ($DryRun) { exit 0 }
    $goalArg = if ($makeGoal) { " $(Escape-BashArg $makeGoal)" } else { "" }
    & wsl bash -c "make -C $(Escape-BashArg $wslDir) -j`$(nproc) TARGET=$(Escape-BashArg $Target)$goalArg"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    if ($Target -eq "native") {
        $binPath = ""
        if ($binBase -and (Test-Path (Join-Path $projDir "$binBase.native"))) {
            $binPath = "$binBase.native"
        } else {
            $natives = @(Get-ChildItem $projDir -Filter "*.native" -ErrorAction SilentlyContinue)
            if ($natives.Count -eq 1) {
                $binPath = $natives[0].Name
            } elseif ($Action -eq "run" -and $natives.Count -gt 1) {
                $names = ($natives | ForEach-Object { $_.Name }) -join ", "
                throw "Piu' binari .native trovati ($names). Apri il file .c che vuoi eseguire o passa -CFile."
            } elseif ($Action -eq "run") {
                throw "Nessun binario .native generato in $projDir"
            }
        }
        if ($binPath) { & wsl ln -sf "$wslDir/$binPath" /tmp/contiki-current.native }
    }

    if ($Action -eq "run" -and $Target -eq "native") {
        $runPrefix = if ($Sudo) { "sudo " } else { "" }
        $runLabel  = if ($Sudo) { "[WSL2 Run (sudo)]" } else { "[WSL2 Run]" }
        if ($ExternalWindow) {
            Write-Host "$runLabel   Avvio finestra WSL esterna per ${runPrefix}./$binPath" -ForegroundColor Green
            $script = "cd $(Escape-BashArg $wslDir) && echo '[Contiki-NG WSL2] ${runPrefix}./$binPath (Ctrl+C per terminare)' && echo '------------------------------------------------------------' && trap 'true' INT; ${runPrefix}./$(Escape-BashArg $binPath); echo ''; read -rp 'Premi Invio per chiudere...'"
            $b64 = [Convert]::ToBase64String([System.Text.Encoding]::UTF8.GetBytes($script))
            Start-Process -FilePath "wsl.exe" -ArgumentList @("bash", "-c", "`"eval `$(echo $b64 | base64 -d)`"")
            exit 0
        }
        Write-Host "$runLabel   ${runPrefix}./$binPath (Ctrl+C per terminare)" -ForegroundColor Green
        Write-Host ("-" * 60) -ForegroundColor DarkGray
        & wsl bash -c "cd $(Escape-BashArg $wslDir) && ${runPrefix}./$(Escape-BashArg $binPath)"
        exit $LASTEXITCODE
    }
} else {
    $vmDir = Convert-ToVmSharedPath $projDir
    if ($Action -eq "clean") {
        Write-Host "[VM Clean] make -C $vmDir TARGET=$Target clean" -ForegroundColor Yellow
        if ($DryRun) { exit 0 }
        Ensure-VmSshReady
        & ssh -p $SshPort -o StrictHostKeyChecking=accept-new "$SshUser@$SshHost" "cd $vmDir && make TARGET=$Target clean"
        exit $LASTEXITCODE
    }

    Write-Host "[VM Build] make -C $vmDir TARGET=$Target" -ForegroundColor Cyan
    if ($DryRun) { exit 0 }
    Ensure-VmSshReady
    & ssh -p $SshPort -o StrictHostKeyChecking=accept-new "$SshUser@$SshHost" "cd $vmDir && make -j`$(nproc) TARGET=$Target"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    if ($Action -eq "run" -and $Target -eq "native") {
        $binName = if ($binBase -and (Test-Path (Join-Path $projDir "$binBase.native"))) { "$binBase.native" } else { "" }
        if (-not $binName) {
            $natives = @(Get-ChildItem $projDir -Filter "*.native" -ErrorAction SilentlyContinue)
            if ($natives.Count -eq 1) { $binName = $natives[0].Name }
        }
        if (-not $binName) { throw "Impossibile determinare il binario .native in $projDir" }
        Write-Host "[VM Run]   ./$binName (Ctrl+C per terminare)" -ForegroundColor Green
        & ssh -t -p $SshPort -o StrictHostKeyChecking=accept-new "$SshUser@$SshHost" "cd $vmDir && ./$binName"
        exit $LASTEXITCODE
    }
}
