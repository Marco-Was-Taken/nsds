# NSDS Apache Spark

Questa cartella contiene i moduli Maven, gli script di gestione del cluster in WSL2, le slide ufficiali delle lezioni, gli appunti completi, i template Java pronti all'uso e il modulo d'esame per la parte di **Apache Spark** del corso **Networked Software for Distributed Systems (NSDS)** al **Politecnico di Milano**.

---

## 🛠️ Ambiente Pre-Installato (WSL2 + Windows)

Tutto il necessario è già installato e configurato:
- **Apache Spark `4.3.0`** (Hadoop `3.5.0`, Scala `2.13`) in **WSL2 (Ubuntu)**: `/opt/spark`
  - **Variabili d'ambiente WSL2**: `/etc/profile.d/spark.sh` (`SPARK_HOME=/opt/spark`, `PATH` con `bin/` e `sbin/`)
  - **Configurazione Standalone Cluster**: `/opt/spark/conf/spark-env.sh` (Master su **`spark://localhost:7077`**, Master Web UI su **`http://localhost:8080`**, Worker Web UI su **`http://localhost:8081`**)
- **Java Runtime**: OpenJDK 17 in WSL2 (`/usr/bin/java`) e JDK 17 / JDK 21 su Windows (selezionati automaticamente da [`run-spark.ps1`](./run-spark.ps1)).

Puoi eseguire i programmi Java sia in **local mode** (`local[4]`, direttamente nella JVM su Windows da IntelliJ o PowerShell), sia sul **Standalone Cluster** in WSL2 (`spark://localhost:7077` o `wsl /opt/spark/bin/spark-submit`).

---

## 📁 Struttura della Cartella

```text
spark/
├── pom.xml                                        # Spark parent POM (spark-lab-template + spark-exam)
├── README.md                                      # Questa guida
├── start-spark.ps1                                # Avvia Spark Master (:7077 / UI :8080) + Worker (UI :8081) in WSL2
├── stop-spark.ps1                                 # Ferma Spark Worker e Master in WSL2
├── run-spark.ps1                                  # Esegue un template o spark-exam con JDK 17/21 e flag --add-opens
├── lectures/                                      # Slide ufficiali delle lezioni (Prof. Alessandro Margara)
│   ├── spark_01_overview.pdf                      # Lezione 1: Big Data, MapReduce, RDD, DAG, Architettura & Lineage
│   ├── spark_02_batch.pdf                         # Lezione 2: Spark SQL, DataFrame, Dataset, Catalyst & Codegen
│   └── spark_03_stream.pdf                        # Lezione 3: Spark Streaming (DStream), Structured Streaming, Event Time & Late Data
├── notes/
│   └── Spark_Lecture_Notes.md                     # Appunti completi delle 3 lezioni & cheatsheet d'esame
├── lab/
│   └── README.md                                  # Cartella per i futuri laboratori Spark
├── spark-lab-template/                            # 6 template Java riutilizzabili + dataset di esempio
│   ├── pom.xml                                    # Apache Spark 4.3.0 (Scala 2.13): core, sql, streaming
│   ├── README.md                                  # Tabella decisionale & comandi rapidi
│   ├── data/                                      # Dataset pronti (words.txt, employees.csv, employees.json)
│   └── src/main/java/com/polimi/spark/template/
│       ├── RddBasicsTemplate.java                 # Lezione 1: RDD, lazy transformations, actions, persist, WordCount
│       ├── SparkSqlDataFrameTemplate.java         # Lezione 2: SparkSession, CSV/JSON, StructType, DataFrame, SQL, explain()
│       ├── SparkDatasetTemplate.java              # Lezione 2: Typed Dataset<T> & Encoders.bean(...)
│       ├── DStreamTemplate.java                   # Lezione 3: DStream stateless, updateStateByKey, reduceByKeyAndWindow
│       ├── StructuredStreamingTemplate.java       # Lezione 3: Unbounded Table, socket/rate, Output Modes
│       └── EventTimeWindowTemplate.java           # Lezione 3: Event time, sliding windows, retraction & withWatermark
├── spark-tutorial/                                # Esempi ufficiali del corso (margara/NSDS_spark_tutorial)
│   ├── pom.xml                                    # Spark 4.3.0 (core, sql, mllib)
│   ├── files/                                     # Dataset degli esercizi (wordcount, bank, iterative, enrichment, ml)
│   └── src/main/java/it/polimi/spark/             # batch/, streaming/, ml/, common/
└── spark-exam/                                    # Modulo pulito pronto per l'Evaluation Lab Spark
    ├── pom.xml
    ├── README.md
    └── src/main/java/com/polimi/nsds/spark/exam/
        └── SparkExamStarter.java
```

---

## 🚀 Gestione Cluster Standalone (WSL2) & Comandi CLI

### 1. Avviare / Fermare Spark Master + Worker in WSL2
```powershell
# Avvia Master (spark://localhost:7077, UI http://localhost:8080) e Worker (UI http://localhost:8081)
.\spark\start-spark.ps1

# Ferma Worker e Master
.\spark\stop-spark.ps1
```

### 2. Comandi CLI Utili (da PowerShell via `wsl`)
```powershell
# Verificare la versione installata
wsl /opt/spark/bin/spark-submit --version

# Aprire la Spark Shell interattiva (Scala) o PySpark in WSL2
wsl /opt/spark/bin/spark-shell
wsl /opt/spark/bin/pyspark

# Eseguire un esempio ufficiale (SparkPi) sul cluster Standalone
wsl /opt/spark/bin/spark-submit --class org.apache.spark.examples.SparkPi --master spark://127.0.0.1:7077 /opt/spark/examples/jars/spark-examples_2.13-4.3.0.jar 10
```

---

## ▶️ Eseguire i Template Java e l'Esame (Local Mode)

> **Importante sul JDK**: Spark `4.3.0` funziona al meglio con **Java 17** (`%USERPROFILE%\.jdks\ms-17.*`) o **Java 21**. Su **Java 24/25** alcune librerie Hadoop richiedono workaround extra.
>
> **Importante su hostname Windows con underscore (`_`)**: Java `URI` rifiuta hostname contenenti `_` (`Invalid Spark URL: spark://HeartbeatReceiver@...`). Tutti i template e `SparkExamStarter` impostano già `.config("spark.driver.host", "127.0.0.1")` e `.config("spark.driver.bindAddress", "127.0.0.1")` (e `run-spark.ps1` esporta anche `SPARK_LOCAL_IP=127.0.0.1`).

### Da PowerShell (consigliato — automatico!)
Lo script [`run-spark.ps1`](./run-spark.ps1) seleziona automaticamente **JDK 17/21**, applica tutti i flag `--add-opens` ed esegue il modulo scelto:

```powershell
# 1. Lezione 1 — RDD Basics & Word Count
.\spark\run-spark.ps1 -MainClass com.polimi.spark.template.RddBasicsTemplate

# 2. Lezione 2 — Spark SQL & DataFrame API (CSV, JSON, SQL, explain)
.\spark\run-spark.ps1 -MainClass com.polimi.spark.template.SparkSqlDataFrameTemplate

# 3. Lezione 2 — Typed Dataset API
.\spark\run-spark.ps1 -MainClass com.polimi.spark.template.SparkDatasetTemplate

# 4. Lezione 3 — Structured Streaming (built-in rate source, nessun netcat richiesto)
.\spark\run-spark.ps1 -MainClass com.polimi.spark.template.StructuredStreamingTemplate -AppArgs @("rate", "update")

# 5. Lezione 3 — Event Time, Sliding Windows & Watermarking
.\spark\run-spark.ps1 -MainClass com.polimi.spark.template.EventTimeWindowTemplate -AppArgs @("update")

# 6. Lezione 3 — DStream / Structured Streaming via TCP socket (avvia prima 'wsl nc -lk 9999' in un altro terminale)
.\spark\run-spark.ps1 -MainClass com.polimi.spark.template.DStreamTemplate -AppArgs @("stateless", "localhost", "9999")
.\spark\run-spark.ps1 -MainClass com.polimi.spark.template.StructuredStreamingTemplate -AppArgs @("socket", "complete", "localhost", "9999")

# 7. Esempi ufficiali del tutorial (spark-tutorial)
.\spark\run-spark.ps1 -Module tutorial -MainClass it.polimi.spark.batch.wordcount.WordCount
.\spark\run-spark.ps1 -Module tutorial -MainClass it.polimi.spark.batch.bank.Bank
.\spark\run-spark.ps1 -Module tutorial -MainClass it.polimi.spark.batch.iterative.InvestmentSimulator

# 8. Modulo d'esame (spark-exam)
.\spark\run-spark.ps1 -Module exam -MainClass com.polimi.nsds.spark.exam.SparkExamStarter
```

### Da IntelliJ IDEA
1. Imposta l'SDK della Run Configuration a **Java 17** (`ms-17.0.21.0.2`) o **Java 21**.
2. Aggiungi in **Run Configuration → Modify options → Add VM options**:
   ```text
   --add-opens=java.base/java.lang=ALL-UNNAMED --add-opens=java.base/java.lang.invoke=ALL-UNNAMED --add-opens=java.base/java.lang.reflect=ALL-UNNAMED --add-opens=java.base/java.io=ALL-UNNAMED --add-opens=java.base/java.net=ALL-UNNAMED --add-opens=java.base/java.nio=ALL-UNNAMED --add-opens=java.base/java.util=ALL-UNNAMED --add-opens=java.base/java.util.concurrent=ALL-UNNAMED --add-opens=java.base/java.util.concurrent.atomic=ALL-UNNAMED --add-opens=java.base/jdk.internal.ref=ALL-UNNAMED --add-opens=java.base/sun.nio.ch=ALL-UNNAMED --add-opens=java.base/sun.nio.cs=ALL-UNNAMED --add-opens=java.base/sun.security.action=ALL-UNNAMED --add-opens=java.base/sun.util.calendar=ALL-UNNAMED --add-opens=java.security.jgss/sun.security.krb5=ALL-UNNAMED
   ```

---

## 📚 Appunti & Template Pronti

- **Appunti Completi delle 3 Lezioni & Trappole d'Esame**: [`notes/Spark_Lecture_Notes.md`](./notes/Spark_Lecture_Notes.md)
- **Indice dei Template & Tabella Decisionale**: [`spark-lab-template/README.md`](./spark-lab-template/README.md)
- **Modulo d'Esame**: [`spark-exam/README.md`](./spark-exam/README.md)
