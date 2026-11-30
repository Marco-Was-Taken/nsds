# Avvia Spark Standalone Master e Worker in WSL2 (/opt/spark) in background
Write-Host "Avvio di Apache Spark Standalone Cluster (Master + Worker) in WSL2..." -ForegroundColor Cyan

# Mantiene viva la distribuzione WSL2 Ubuntu in background
Invoke-WmiMethod -Class Win32_Process -Name Create -ArgumentList "wsl.exe -d Ubuntu --exec dbus-launch true" | Out-Null

wsl -u root /opt/spark/nsds-start.sh
if ($LASTEXITCODE -ne 0) {
    Write-Host "Errore durante l'avvio di Apache Spark in WSL2." -ForegroundColor Red
    exit 1
}

Write-Host "Apache Spark 4.3.0 attivo!" -ForegroundColor Green
Write-Host "  - Master URL : spark://localhost:7077" -ForegroundColor Cyan
Write-Host "  - Master UI  : http://localhost:8080" -ForegroundColor Cyan
Write-Host "  - Worker UI  : http://localhost:8081" -ForegroundColor Cyan
