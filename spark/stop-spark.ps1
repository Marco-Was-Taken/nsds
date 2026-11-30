# Ferma Spark Standalone Worker e Master in WSL2 (/opt/spark)
Write-Host "Arresto di Apache Spark Standalone Cluster in WSL2..." -ForegroundColor Yellow

wsl -u root /opt/spark/nsds-stop.sh
Write-Host "Apache Spark fermato." -ForegroundColor Green
