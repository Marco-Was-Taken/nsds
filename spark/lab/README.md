# Apache Spark Labs

Questa cartella raccoglie le tracce, i dataset, le slide e gli starter dei laboratori di **Apache Spark** del corso NSDS:

- **[`lab1/`](./lab1/)**: Lab 1 (2026) + **Eval Lab 2022**
  - Slide: [`NSDS26_spark_lab.pdf`](./lab1/slides/NSDS26_spark_lab.pdf)
  - Esercizi: `Bank.java`, `FriendsComputation.java`, `EventEnrichment.java`, `Cities.java` (Eval 2022)
  - Dataset: [`lab1/files/`](./lab1/files/)
- **[`lab2/`](./lab2/)**: Lab 2 (2026) — **Eval Lab 2025 (`ProductAnalytics`)**
  - Slide: [`NSDS25_spark_eval.pdf`](./lab2/slides/NSDS25_spark_eval.pdf)
  - Starter: [`ProductAnalyticsXX.java`](./lab2/src/main/java/it/polimi/nsds/eval/ProductAnalyticsXX.java)
  - Dataset: [`lab2/input/`](./lab2/input/) (`products.csv`, `historicalPurchases.csv`)

## ▶️ Esecuzione Rapida (PowerShell dalla root del repo)

```powershell
# Lab 1
.\spark\run-spark.ps1 -Module lab1 -MainClass it.polimi.nsds.spark.lab.friends.FriendsComputation
.\spark\run-spark.ps1 -Module lab1 -MainClass it.polimi.nsds.spark.lab.cities.Cities
.\spark\run-spark.ps1 -Module lab1 -MainClass it.polimi.nsds.spark.lab.bank.Bank

# Lab 2 (Eval 2025)
.\spark\run-spark.ps1 -Module lab2 -MainClass it.polimi.nsds.eval.ProductAnalyticsXX
```

Per i pattern risolti pronti all'uso per lab ed esame consulta:
- [`../notes/Spark_Lecture_Notes.md`](../notes/Spark_Lecture_Notes.md) — Appunti delle lezioni + pattern d'esame
- [`../spark-lab-template/README.md`](../spark-lab-template/README.md) — 8 template Java pronti all'uso
