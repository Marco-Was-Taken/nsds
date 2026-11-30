# Spark Lab & Exam Templates — Indice Rapido

Questa cartella (`com.polimi.spark.template`) raccoglie **6 template Java pronti all'uso** che coprono tutte le API presentate nelle tre lezioni di Apache Spark (**RDD**, **Spark SQL / DataFrame / Dataset**, **Spark Streaming DStreams**, **Structured Streaming**, **Event Time & Watermarking**).

> **Appunti completi**: consulta [`Spark_Lecture_Notes.md`](../notes/Spark_Lecture_Notes.md).

---

## 🧭 Quale Template Usare? (Tabella Decisionale)

| Lezione & Argomento | Template da Usare | Concetti / API Chiave |
| :--- | :--- | :--- |
| **Lezione 1 — Spark Core & RDD** | [`RddBasicsTemplate.java`](./src/main/java/com/polimi/spark/template/RddBasicsTemplate.java) | `SparkConf`, `JavaSparkContext`, `parallelize`, `textFile`, lazy `map`/`flatMap`/`reduceByKey`, `persist(StorageLevel)`, `reduce`, `collect` |
| **Lezione 2 — Spark SQL & DataFrame** | [`SparkSqlDataFrameTemplate.java`](./src/main/java/com/polimi/spark/template/SparkSqlDataFrameTemplate.java) | `SparkSession`, `spark.read().csv/json`, `StructType`/`StructField`, `filter`/`select`/`groupBy`/`agg`, `createOrReplaceTempView`, `spark.sql`, `explain(true)` |
| **Lezione 2 — Typed Dataset** | [`SparkDatasetTemplate.java`](./src/main/java/com/polimi/spark/template/SparkDatasetTemplate.java) | `Dataset<T>`, `Encoders.bean(Class)`, `Encoders.STRING()`, `FilterFunction`, `MapFunction` |
| **Lezione 3 — DStream API (Classic)** | [`DStreamTemplate.java`](./src/main/java/com/polimi/spark/template/DStreamTemplate.java) | `JavaStreamingContext`, `socketTextStream`, modalità `stateless`, `stateful` (`updateStateByKey` + checkpoint), `window` (`reduceByKeyAndWindow`) |
| **Lezione 3 — Structured Streaming** | [`StructuredStreamingTemplate.java`](./src/main/java/com/polimi/spark/template/StructuredStreamingTemplate.java) | `readStream` (`rate` o `socket`), Unbounded Table, `writeStream().outputMode("complete" \| "update" \| "append")`, `StreamingQuery` |
| **Lezione 3 — Event Time & Late Data** | [`EventTimeWindowTemplate.java`](./src/main/java/com/polimi/spark/template/EventTimeWindowTemplate.java) | `withWatermark("eventTime", ...)`, `window(col("eventTime"), "10 seconds", "5 seconds")`, retraction & state garbage collection |

---

## ▶️ Comandi Rapidi di Esecuzione (PowerShell dalla root del repo)

```powershell
# Batch (terminano subito mostrando l'output in console)
.\spark\run-spark.ps1 -MainClass com.polimi.spark.template.RddBasicsTemplate
.\spark\run-spark.ps1 -MainClass com.polimi.spark.template.SparkSqlDataFrameTemplate
.\spark\run-spark.ps1 -MainClass com.polimi.spark.template.SparkDatasetTemplate

# Streaming self-contained (usano la sorgente 'rate' integrata, fermare con Ctrl+C)
.\spark\run-spark.ps1 -MainClass com.polimi.spark.template.StructuredStreamingTemplate -AppArgs @("rate", "update")
.\spark\run-spark.ps1 -MainClass com.polimi.spark.template.EventTimeWindowTemplate -AppArgs @("update")

# Streaming via socket TCP (in un altro terminale avvia: wsl nc -lk 9999)
.\spark\run-spark.ps1 -MainClass com.polimi.spark.template.DStreamTemplate -AppArgs @("window", "localhost", "9999")
.\spark\run-spark.ps1 -MainClass com.polimi.spark.template.StructuredStreamingTemplate -AppArgs @("socket", "complete", "localhost", "9999")
```
