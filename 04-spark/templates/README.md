# Spark Lab & Exam Templates — Indice Rapido

Questa cartella (`com.polimi.spark.template`) raccoglie **8 template Java pronti all'uso** che coprono tutte le API delle lezioni di Apache Spark e tutti i pattern ricorrenti nei laboratori e negli Evaluation Lab (**RDD**, **Spark SQL / DataFrame / Join / Top-N**, **Typed Dataset**, **Computazioni Iterative**, **DStream + `mapWithState`**, **Structured Streaming**, **Stream–Static Join & Multi-Query**, **Event Time & Watermarking**).

> **Appunti completi**: consulta [`Spark_Lecture_Notes.md`](../notes/Spark_Lecture_Notes.md).

---

## 🧭 Quale Template Usare? (Tabella Decisionale)

| Lezione / Scenario | Template da Usare | Concetti / API Chiave |
| :--- | :--- | :--- |
| **Lezione 1 — Spark Core & RDD** | [`RddBasicsTemplate.java`](./src/main/java/com/polimi/spark/template/RddBasicsTemplate.java) | `SparkConf`, `JavaSparkContext`, `parallelize`, `textFile`, lazy `map`/`flatMap`/`reduceByKey`, `persist(StorageLevel)`, `reduce`, `collect` |
| **Lezione 2 + Lab — Spark SQL, Join, Top-N & Cache** | [`SparkSqlDataFrameTemplate.java`](./src/main/java/com/polimi/spark/template/SparkSqlDataFrameTemplate.java) | `SparkSession`, `csv/json`, `StructType`, `cache()`, `left_outer` join + `coalesce(..., lit(0))`, `when/otherwise`, `orderBy().limit(N)`, `max_by`, `first().getLong(0)`, `spark.sql`, `explain(true)` |
| **Lezione 2 — Typed Dataset** | [`SparkDatasetTemplate.java`](./src/main/java/com/polimi/spark/template/SparkDatasetTemplate.java) | `Dataset<T>`, `Encoders.bean(Class)`, `Encoders.STRING()`, `FilterFunction`, `MapFunction` |
| **Lab 1 & Eval 2022 — Computazioni Iterative & Fixpoint** | [`IterativeComputationTemplate.java`](./src/main/java/com/polimi/spark/template/IterativeComputationTemplate.java) | Loop `while` su DataFrame (`MapFunction<Row, Row>` + `Encoders.row` + `RowFactory`), Transitive Closure (`self-join` + `union` + `distinct`), Loop su RDD (`cache`/`unpersist` per evitare ricalcoli) |
| **Lezione 3 — DStream API (Classic)** | [`DStreamTemplate.java`](./src/main/java/com/polimi/spark/template/DStreamTemplate.java) | `JavaStreamingContext`, `socketTextStream`, modalità `stateless`, `stateful` (`updateStateByKey` + checkpoint), `mapwithstate` (`StateSpec`), `window` (`reduceByKeyAndWindow`) |
| **Lezione 3 — Structured Streaming** | [`StructuredStreamingTemplate.java`](./src/main/java/com/polimi/spark/template/StructuredStreamingTemplate.java) | `readStream` (`rate` o `socket`), Unbounded Table, `writeStream().outputMode("complete" \| "update" \| "append")`, `StreamingQuery` |
| **Lab 1 & Eval 2025 — Stream–Static Join & Multi-Query** | [`StreamStaticJoinTemplate.java`](./src/main/java/com/polimi/spark/template/StreamStaticJoinTemplate.java) | Batch Top-N `.cache()` + Stream–Static `join`, `rate` stream con `when/otherwise`, `window(...)` + `sum(...)`, `outputMode("update")`, `spark.streams().awaitAnyTermination()` |
| **Lezione 3 — Event Time & Late Data** | [`EventTimeWindowTemplate.java`](./src/main/java/com/polimi/spark/template/EventTimeWindowTemplate.java) | `withWatermark("eventTime", ...)`, `window(col("eventTime"), "10 seconds", "5 seconds")`, `count` & `sum`, retraction (`update`) vs finalized (`append`) |

---

## ▶️ Comandi Rapidi di Esecuzione (PowerShell dalla root del repo)

```powershell
# Batch (terminano subito mostrando l'output in console)
mvn -f 04-spark/templates/pom.xml exec:java -Dexec.mainClass=com.polimi.spark.template.RddBasicsTemplate
mvn -f 04-spark/templates/pom.xml exec:java -Dexec.mainClass=com.polimi.spark.template.SparkSqlDataFrameTemplate
mvn -f 04-spark/templates/pom.xml exec:java -Dexec.mainClass=com.polimi.spark.template.SparkDatasetTemplate
mvn -f 04-spark/templates/pom.xml exec:java -Dexec.mainClass=com.polimi.spark.template.IterativeComputationTemplate

# Streaming self-contained (usano la sorgente 'rate' integrata, fermare con Ctrl+C)
mvn -f 04-spark/templates/pom.xml exec:java -Dexec.mainClass=com.polimi.spark.template.StructuredStreamingTemplate -Dexec.args=@("rate", "update")
mvn -f 04-spark/templates/pom.xml exec:java -Dexec.mainClass=com.polimi.spark.template.StreamStaticJoinTemplate
mvn -f 04-spark/templates/pom.xml exec:java -Dexec.mainClass=com.polimi.spark.template.EventTimeWindowTemplate -Dexec.args=@("update")

# Streaming via socket TCP (in un altro terminale avvia: wsl nc -lk 9999)
mvn -f 04-spark/templates/pom.xml exec:java -Dexec.mainClass=com.polimi.spark.template.DStreamTemplate -Dexec.args=@("mapwithstate", "localhost", "9999")
mvn -f 04-spark/templates/pom.xml exec:java -Dexec.mainClass=com.polimi.spark.template.StructuredStreamingTemplate -Dexec.args=@("socket", "complete", "localhost", "9999")
```
