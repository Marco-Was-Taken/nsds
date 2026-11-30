# Apache Spark — Appunti Completi delle Lezioni & Guida Rapida (NSDS)

> Basato sulle slide ufficiali del Prof. Alessandro Margara (Politecnico di Milano):
> - [`spark_01_overview.pdf`](../lectures/spark_01_overview.pdf) — Big Data, MapReduce, RDD, Execution Model, Architettura & Lineage
> - [`spark_02_batch.pdf`](../lectures/spark_02_batch.pdf) — Spark SQL, DataFrame, Dataset, Catalyst Optimizer & Code Generation
> - [`spark_03_stream.pdf`](../lectures/spark_03_stream.pdf) — Spark Streaming (DStream), Structured Streaming, Event Time & Late Data

---

## 1. Tabella Decisionale Rapida: Quale API Spark Usare?

| Scenario / Requisito | Modulo & Astrazione Spark | Classe Entry Point | Template Pronto |
| :--- | :--- | :--- | :--- |
| Elaborazione batch a basso livello / dati non strutturati / controllo esplicito di partizioni e caching | **Spark Core** — `JavaRDD<T>` / `JavaPairRDD<K,V>` | `SparkConf` + `JavaSparkContext` | [`RddBasicsTemplate.java`](../spark-lab-template/src/main/java/com/polimi/spark/template/RddBasicsTemplate.java) |
| Elaborazione batch su dati strutturati (CSV/JSON), join (`left_outer` + `coalesce`), Top-N (`limit`), aggregazioni SQL | **Spark SQL** — **DataFrame** (`Dataset<Row>`) o **SQL API** (`spark.sql(...)`) | `SparkSession.builder()` | [`SparkSqlDataFrameTemplate.java`](../spark-lab-template/src/main/java/com/polimi/spark/template/SparkSqlDataFrameTemplate.java) |
| Dati strutturati con controllo tipi a *compile-time* e lambda Java custom su POJO | **Spark SQL** — **Typed Dataset** (`Dataset<T>` + `Encoders.bean(...)`) | `SparkSession.builder()` | [`SparkDatasetTemplate.java`](../spark-lab-template/src/main/java/com/polimi/spark/template/SparkDatasetTemplate.java) |
| Loop iterativi fino a convergenza / soglia (DataFrame `MapFunction<Row, Row>`, Transitive Closure, RDD) | **Spark SQL / Core** — `cache()` + `unpersist()` nel ciclo `while` | `SparkSession.builder()` | [`IterativeComputationTemplate.java`](../spark-lab-template/src/main/java/com/polimi/spark/template/IterativeComputationTemplate.java) |
| Stream processing micro-batch classico su RDD (`updateStateByKey`, `mapWithState`, `reduceByKeyAndWindow`) | **Spark Streaming** — `JavaDStream<T>` / `JavaPairDStream<K,V>` | `JavaStreamingContext` | [`DStreamTemplate.java`](../spark-lab-template/src/main/java/com/polimi/spark/template/DStreamTemplate.java) |
| Stream processing dichiarativo con modello *Unbounded Table* (stessa API del batch, esecuzione incrementale) | **Structured Streaming** — `spark.readStream()` → `writeStream()` | `SparkSession.builder()` | [`StructuredStreamingTemplate.java`](../spark-lab-template/src/main/java/com/polimi/spark/template/StructuredStreamingTemplate.java) |
| **Stream–Static Join** (arricchimento stream con batch cachato) & **più StreamingQuery concorrenti** | **Structured Streaming** — `stream.join(cachedStaticDf)` + `awaitAnyTermination()` | `SparkSession.builder()` | [`StreamStaticJoinTemplate.java`](../spark-lab-template/src/main/java/com/polimi/spark/template/StreamStaticJoinTemplate.java) |
| Aggregazioni su finestre in **Event Time**, gestione *late data* (*retraction*) e bounding dello stato (*watermark*) | **Structured Streaming** — `withWatermark(...)` + `window(...)` | `SparkSession.builder()` | [`EventTimeWindowTemplate.java`](../spark-lab-template/src/main/java/com/polimi/spark/template/EventTimeWindowTemplate.java) |

---

## 2. Lezione 1 — Overview, MapReduce, RDD, DAG e Architettura (`spark_01_overview.pdf`)

### 2.1 Big Data Processing & Modello Dataflow
Le tecnologie di **Big Data processing** abilitano analytics su larga scala (es. analisi del comportamento utenti) eseguendo computazioni su cluster di macchine. Il paradigma nasce nei primi anni 2000 con **Google MapReduce**, il cui obiettivo è offrire un'API semplice astraendo le complessità della distribuzione:
1. **Data distribution** (partizionamento e replicazione dei dati).
2. **Scheduling of computation** (allocazione dei task sui nodi).
3. **Fault tolerance** (gestione dei crash di nodi).
4. **Stragglers** (gestione di nodi lenti mediante ri-scheduling/speculative execution).

#### Dataflow Programming Model & Esempio Word Count
Un programma è espresso come grafo di operatori (`A → B → C`) istanziati in parallelo (`A1..A3`, `B1..B3`, `C1..C3`). Quando un operatore richiede di raggruppare dati per chiave (es. `B → C`), avviene uno **shuffle** all-to-all sulla rete.

Nell'esempio classico **Word Count**:
- **Map (`M1`, `M2`, `M3`)**: legge porzioni di testo in parallelo e produce coppie `<parola, 1>` (es. `<Hello, 1>`, `<Spark, 1>`, `<Apache, 1>`).
- **Shuffle / Partitioning per chiave**: instrada tutte le coppie con la stessa chiave allo stesso Reducer (es. `[A-G] → R1`, `[H-O] → R2`, `[P-Z] → R3`).
- **Reduce (`R1`, `R2`, `R3`)**: data una parola e la lista delle sue occorrenze, somma e produce `<Apache, 1>`, `<Hello, 2>`, `<Spark, 2>`.

#### Perché MapReduce funziona bene — e i suoi limiti
- **Punto di forza**: gli operatori sono **indipendenti e stateless** (l'output dipende solo dall'input) → nessuna sincronizzazione tra operatori; in caso di crash o straggler basta **rieseguire il singolo task** ottenendo lo stesso risultato. I task vengono schedulati sfruttando la **data locality** (il più vicino possibile ai dati su disco locale).
- **Limiti di MapReduce**:
  - Limitato rigidamente a **due soli stage** (`Map` e `Reduce`).
  - Computazioni multi-stage o iterative richiedono invocazioni multiple del framework, scrivendo ogni volta risultati intermedi su **disco / filesystem distribuito (HDFS)**.

---

### 2.2 Apache Spark: Modello di Programmazione e RDD
**Apache Spark** è uno *unified analytics engine* (batch, streaming, SQL/structured, MLlib, GraphX) basato sullo stesso modello dataflow e sulla stessa strategia di scheduling a stage di MapReduce, ma:
- **Più espressivo**: supporta DAG arbitrari multi-stage e computazioni iterative.
- **Più efficiente**: consente il **caching dei dati in memoria principale (RAM)** nei worker, evitando I/O su disco continuo.

#### Componenti di un Cluster Spark
```text
+---------------------------+        +-----------------+        +-------------------------+
|       Master Node         |        |                 | -----> | Worker Node 1           |
|  +---------------------+  |        | Cluster Manager |        |  [ Task ]   [ Cache ]   |
|  |   Driver Program    |  | -----> |                 |        +-------------------------+
|  |  [ SparkContext ]   |  |        |                 |        +-------------------------+
|  +---------------------+  |        |                 | -----> | Worker Node 2           |
+---------------------------+        +-----------------+        |  [ Task ]   [ Cache ]   |
                                                                +-------------------------+
```
- **Master**: accetta i job dai *driver program*, li scompone in **stages** e poi in **task elementari**, e li schedula sui worker disponibili.
- **Worker** (tipicamente uno per host, usando tutti i core disponibili): esegue i task assegnati e ospita la **cache** (in RAM o su disco) delle partizioni degli RDD persistiti.
- **Driver Program**: il programma scritto dallo sviluppatore che sottomette job al cluster attraverso un oggetto **`SparkContext`** (`JavaSparkContext` in Java).
  - **Regola fondamentale**: **solo un `SparkContext` può essere attivo per JVM** (`sc.close()` lo chiude consentendone l'apertura di uno nuovo).
- **Modalità di esecuzione**:
  - **Cluster mode**: l'applicazione viene impacchettata in un `.jar` e sottomessa al cluster tramite script (`spark-submit`). Il driver gira tipicamente sul master.
  - **Local mode**: driver e worker girano nella **stessa JVM** (per test e debug). Impostare `master = "local[n]"` richiede a Spark di usare $n$ core/thread per i worker.

#### Inizializzazione in Java (Spark Core)
```java
SparkConf conf = new SparkConf()
        .setAppName("MyApp")
        .setMaster("local[4]");
JavaSparkContext sc = new JavaSparkContext(conf);
// ...
sc.close();
```

#### RDD (Resilient Distributed Dataset)
L'astrazione centrale di Spark Core è l'**RDD**: una collezione **immutabile**, **partizionata** sui nodi del cluster, elaborabile in parallelo e **fault-tolerant**.

- **Creazione di un RDD**:
  1. Da una collezione locale nel driver:
     ```java
     List<String> data = Arrays.asList("A", "B", "C", "D");
     JavaRDD<String> dataRDD = sc.parallelize(data);
     ```
  2. Da dataset esterni (filesystem locale, HDFS, topic Kafka, DBMS, ...):
     ```java
     JavaRDD<String> lines = sc.textFile("data.txt");
     ```

- **Due tipi di operazioni sugli RDD**:
  1. **Transformations** *(lazy)*: creano un nuovo RDD a partire da uno esistente (es. `map`, `flatMap`, `filter`, `reduceByKey`, `join`). **Non eseguono subito alcun calcolo**: registrano solo il grafo della computazione (*lineage*).
  2. **Actions** *(eager)*: scatenano l'esecuzione del DAG e restituiscono un risultato al driver o scrivono su storage esterno (es. `reduce`, `collect`, `count`, `take`, `saveAsTextFile`).

```java
JavaRDD<String> lines = sc.textFile("data.txt");          // Creazione RDD
JavaRDD<Integer> linesLen = lines.map(s -> s.length());   // Transformation (LAZY)
int totLen = linesLen.reduce((a, b) -> a + b);            // Action -> esegue il Job!
```

- **Ricalcolo di default vs Caching / Persistence**:
  - Di default, **ogni RDD trasformato viene ricalcolato da zero ogni volta che il driver lancia un'action** su di esso (direttamente o indirettamente).
  - Se un RDD viene riusato in più action o iterazioni, lo sviluppatore può chiamare `rdd.cache()` o `rdd.persist(StorageLevel)` per mantenerlo nella cache dei worker.
  - **Livelli di storage disponibili**:
    - `MEMORY_ONLY` (oggetti deserializzati in RAM — default di `cache()`).
    - `MEMORY_ONLY_SER` (oggetti serializzati in RAM — meno memoria, più CPU).
    - `MEMORY_AND_DISK_SER` (RAM + spill su disco serializzato).
    - `DISK_ONLY` (solo su disco serializzato).

---

### 2.3 Execution Model (DAG → Stages → Tasks) & Fault Tolerance

#### Come viene creato ed eseguito un Job
Ogni volta che il driver incontra un'**Action**, Spark crea un nuovo **Job**:
1. Il `SparkContext` costruisce la topologia del **DAG logico** (nodi intermedi = transformations, nodo finale = action).
2. Il DAG logico è tradotto in un **Physical Execution Plan** suddiviso in **Stages**:
   - Ogni **Stage** contiene una sequenza di operazioni eseguibili in pipeline **senza shuffle intermedio di dati** (dipendenze *narrow*, es. `map` → `filter`).
   - Uno **shuffle** (es. `reduceByKey`, `groupByKey`, `join` su chiavi non co-partizionate) introduce il confine tra uno stage e il successivo.
3. Ogni **Stage** viene diviso in **Tasks**: **un task per ogni partizione** dell'RDD.
4. I task sono schedulati sul cluster considerando:
   - **Data locality** (eseguire il task sullo stesso worker dove risiede la partizione da leggere).
   - **Dipendenze tra task/stage**.

#### Fault Tolerance basata su Lineage
Spark **non** replica su disco ogni RDD intermedio come faceva MapReduce:
- Mantiene il grafo delle trasformazioni che hanno generato l'RDD (**lineage**).
- Se una partizione di un RDD va persa per il crash di un worker, Spark la **ricalcola automaticamente** partendo dagli RDD padre (e ricorsivamente indietro fino al primo RDD ancora disponibile in cache o, nel caso peggiore, fino alla sorgente).
- **Punto cruciale**: poiché gli RDD sono partizionati, in caso di guasto vengono **ricalcolate solo le partizioni perse**, non l'intero dataset!

---

## 3. Lezione 2 — Spark SQL, DataFrame, Dataset & Ottimizzazione (`spark_02_batch.pdf`)

### 3.1 Spark SQL e il Valore dello Schema
**Spark SQL** è il modulo di Spark dedicato ai **dati strutturati**: ogni dataset possiede uno **schema noto** (numero, nomi e tipi delle colonne/campi).
La presenza dello schema porta **due grandi vantaggi**:
1. **API dichiarativa di livello più alto**, derivata dai linguaggi dei DBMS relazionali.
2. **Ottimizzazione automatica**: conoscendo schema e operatori relazionali predefiniti, il motore di esecuzione può riscrivere e ottimizzare il piano di esecuzione (cosa impossibile su funzioni lambda arbitrarie di RDD).

Spark SQL offre **tre API** che girano **tutte sullo stesso motore Spark SQL** (e si può passare liberamente dall'una all'altra nella stessa applicazione):
1. **SQL API** (query SQL standard come stringhe — da Java, CLI o JDBC/ODBC).
2. **DataFrame API** (`Dataset<Row>` — tabella relazionale programmatica con colonne nominate e schema noto).
3. **Dataset API** (`Dataset<T>` — collezione tipizzata con oggetti/strutture Java e **Encoder** specializzati).

> **Encoder dei Dataset**: i Dataset usano un *encoder* specializzato per serializzare gli oggetti in un formato binario compatto noto a Spark. Conoscendo esattamente il layout binario dei campi, Spark può eseguire molte operazioni (**filtering, sorting, hashing, ...**) **senza deserializzare l'oggetto Java**!

### 3.2 Confronto: SQL vs DataFrame vs Dataset (Slide 17)

| API | Tipo Java | Pro | Contro |
| :--- | :--- | :--- | :--- |
| **SQL** | `spark.sql("...")` → `Dataset<Row>` | Totalmente dichiarativo; **massima ottimizzazione automatica** (Catalyst) | Flessibilità ridotta; **errori di sintassi/colonne rilevati solo a runtime** |
| **DataFrame** | `Dataset<Row>` | Equivalente a SQL ma programmatico; **ottimizzazione automatica**; **errori di sintassi API rilevati a compile-time** | Flessibilità ridotta (nomi colonne sono comunque stringhe, verificati a runtime) |
| **Dataset** | `Dataset<T>` (es. `Dataset<Employee>`) | **Tipizzato**: errori di tipo/sintassi a **compile-time**; **maggiore flessibilità** grazie alle lambda definite dall'utente | Le UDF/lambda utente sono opache → **minori opportunità di ottimizzazione** per il motore |

### 3.3 `SparkSession`, Creazione e Operazioni su DataFrame

#### Inizializzazione (`SparkSession`)
`SparkSession` è il punto di accesso unificato a Spark SQL (equivalente a `SparkContext` per Spark Core), costruito tramite *builder*:
```java
SparkSession spark = SparkSession.builder()
        .appName("App name")
        .master("local[4]")
        .config("spark.sql.shuffle.partitions", "4")
        .getOrCreate();
```

#### Creazione di DataFrame
- **Da sorgenti esterne (`spark.read()`)**:
  ```java
  Dataset<Row> dfJson = spark.read().json("employees.json");
  Dataset<Row> dfCsv  = spark.read().option("header", "true").csv("employees.csv");
  Dataset<String> dfTxt = spark.read().textFile("words.txt");
  // Anche spark.read().jdbc(...)
  ```
- **Da un RDD con schema programmatico (`StructType` / `StructField`)**:
  ```java
  List<StructField> fields = new ArrayList<>();
  fields.add(DataTypes.createStructField("name", DataTypes.StringType, false));
  fields.add(DataTypes.createStructField("age", DataTypes.IntegerType, true));
  StructType schema = DataTypes.createStructType(fields);

  Dataset<Row> df = spark.createDataFrame(rowRdd, schema);
  ```
  *(In alternativa, lo schema può essere inferito via reflection da un JavaBean con `spark.createDataFrame(beanRdd, MyBean.class)`.)*

#### Operazioni Principali (Algebra Relazionale, Aggregazioni, SQL)
- **Debug**: `df.show();` stampa una tabella testuale su standard output (ideale su piccoli dataset); `df.printSchema();` mostra lo schema.
- **DataFrame API** (in Java si usano i metodi statici di `org.apache.spark.sql.functions.*` come `col(...)` e `.plus(...)`, `.gt(...)`):
  ```java
  Dataset<Row> res = df
          .filter(col("age").gt(18))
          .select(col("name"), col("salary").plus(10).alias("new_salary"));
  ```
- **Operatori supportati**:
  - Algebra relazionale completa: `select`, `filter`/`where`, `join`, `orderBy`, `distinct`, ...
  - Aggregazioni built-in: `count()`, `countDistinct()`, `avg()`, `sum()`, `min()`, `max()`.
  - Aggregazioni custom: estendendo `UserDefinedAggregateFunction` (o `Aggregator` nelle versioni più recenti).
- **SQL API**:
  ```java
  employeeDf.createOrReplaceTempView("employee");
  Dataset<Row> resultDF = spark.sql("SELECT * FROM employee WHERE salary < 100");
  ```

---

### 3.4 Motore di Ottimizzazione Spark SQL (Catalyst & Code Generation)
Tutte le query (SQL, DataFrame, Dataset) vengono **compilate in operazioni classiche su RDD** passando attraverso una pipeline di ottimizzazione a 4 fasi (slide 18–21):

```text
SQL Query / DataFrame
        │
        ▼
[ Unresolved Logical Plan ] ◄─── ( Catalog )
        │  Analysis
        ▼
[ Logical Plan ]
        │  Logical Optimization  (column pruning, join reordering, filter push down)
        ▼
[ Optimized Logical Plan ]
        │  Physical Planning     (es. Broadcast Hash Join vs Sort-Merge Join)
        ▼
[ Multiple Physical Plans ] ──► [ Cost Model ] ──► [ Selected Physical Plan ]
                                                           │  Code Generation
                                                           ▼
                                                        [ RDDs ]
```

1. **Analysis**: risolve nomi di tabelle, colonne e tipi consultando il **Catalog**.
2. **Logical Optimization** *(regole ed euristiche classiche dei DBMS)*:
   - **Column pruning** (scarta subito le colonne non necessarie).
   - **Filter push down** (sposta i filtri il più vicino possibile alla sorgente dati per ridurre i dati letti/trasferiti).
   - **Join reordering**, constant folding, ecc.
3. **Physical Planning & Cost Model**:
   - Traduce il *"cosa fare"* nel *"come / dove farlo"*: ad esempio, una `join` può diventare una **Broadcast Hash Join** (se una tabella è piccola e conviene inviarla in broadcast a tutti i worker) oppure una **Sort-Merge Join**.
   - Tra più piani fisici candidati, ne sceglie uno minimizzando una **funzione di costo** stimata su cardinalità delle tabelle, distribuzione dei dati, operatori e selettività dei filtri.
4. **Code Generation & Formato Binario**:
   - **Whole-Stage Code Generation**: compila un intero stage in **codice JVM semplificato e ottimizzato** (eliminando chiamate virtuali e overhead iteratore per riga).
   - Adotta un **formato binario efficiente** per CPU e memoria (es. una tabella in cache viene memorizzata in **formato colonnare**, eventualmente compresso).

> **Astrazione e Debugging (Slide 22)**: poiché la code generation rende meno immediato capire l'esecuzione effettiva, Spark offre nella **Web UI (SQL visualization tool)** il dettaglio del piano fisico e la sua corrispondenza con **Jobs** e **Stages** (e da codice `df.explain(true)` stampa tutti i piani) per individuare eventuali colli di bottiglia.

---

## 4. Lezione 3 — Spark Streaming, Structured Streaming, Time & Late Data (`spark_03_stream.pdf`)

### 4.1 Batch Processing vs Stream Processing
- **Batch processing**: opera su **dataset statici** che non cambiano nel tempo.
- **Stream processing**: opera su **dataset dinamici** che cambiano continuamente — nuovi dati vengono accodati continuamente allo stream (es. letture da sensori).
- **Obiettivo**: aggiornare continuamente i risultati man mano che arrivano nuovi dati.
- **Requisiti**: gestire **alti tassi di generazione** (*high throughput*) e produrre nuovi risultati con **bassa latenza** (*timely reactions*).

### 4.2 Micro-Batching vs Continuous Processing

```text
input data stream ──► [ Spark Streaming ] ──► batches of input data ──► [ Spark Engine ] ──► batches of processed data
```

| Approccio | Come funziona | Pro | Contro |
| :--- | :--- | :--- | :--- |
| **Micro-batching** *(Spark Streaming & Structured Streaming)* | Suddivide lo stream in piccoli batch temporali processati (quasi) indipendentemente dallo Spark Engine; produce un risultato per ogni batch | **Adattamento dinamico più semplice**: le decisioni di scheduling cambiano nel tempo; **elasticità** (aggiungere/rimuovere risorse dinamicamente) | **Latenza di elaborazione maggiore** (legata al batch interval / scheduling overhead) |
| **Continuous processing** *(es. Flink / Storm)* | Gli operatori sono **deployati staticamente** (non schedulati on demand); ogni evento fluisce ed è elaborato appena arriva | Latenza minima (evento per evento) | Adattamento dinamico, riconfigurazione ed elasticità più complessi |

---

### 4.3 Classic Spark Streaming — DStream API (Slides 7–17)
L'astrazione principale di Spark Streaming classico è il **DStream (*Discretized Stream*)**:
- Internamente è rappresentato come una **sequenza di RDD** (uno per ogni *batch interval*).
- Ogni operazione su un DStream si traduce in operazioni applicate agli RDD sottostanti:
  - **Trasformazioni Stateless** (`map`, `flatMap`, `filter`, `union`, `reduce`, `reduceByKey`): vengono eseguite **separatamente su ciascun RDD** del DStream (es. Word Count su ogni singolo micro-batch).
  - **Trasformazioni Stateful** (preservano stato tra micro-batch successivi):
    1. **`updateStateByKey`**: crea uno *state DStream* che mantiene un key-value store, aggiornando lo stato di ogni chiave con una funzione `(newValues, previousState)` *(richiede `ssc.checkpoint(...)`)*.
    2. **`mapWithState`**: consente di aggiornare lo stato e usarlo direttamente nella trasformazione (più efficiente per word count cumulativo tra RDD).
    3. **Windows (Finestre Scorrevoli)**: applicano trasformazioni su una finestra scorrevole di dati definita da **due parametri**:
       - **Window length**: durata totale della finestra (quanti batch passati include).
       - **Sliding interval**: frequenza/intervallo con cui l'operazione sulla finestra viene eseguita.
       - **Vincolo obbligatorio**: **entrambi i parametri DEVONO essere multipli interi del *batch interval*** del DStream sorgente!
       - Operazioni windowed tipiche: `countByWindow`, `reduceByWindow`, `countByKeyAndWindow`, `reduceByKeyAndWindow`.

#### Fault Tolerance in Spark Streaming (Slide 17)
Oltre alla *lineage* degli RDD, Spark Streaming **replica i dati di ingresso** ricevuti dai receiver su più worker. In caso di guasto di un nodo si distinguono due casi:
1. **Dati ricevuti e già replicati**: sopravvivono al guasto perché esiste una copia su altri nodi del cluster.
2. **Dati ricevuti ma non ancora replicati**: l'unico modo per recuperarli senza perdita è **rileggerli dalla sorgente**, se questa supporta il replay (es. un **topic Apache Kafka**!).

---

### 4.4 Structured Streaming (Slides 18–27)
**Structured Streaming** è costruito direttamente sopra il motore **Spark SQL**:
- **Idea chiave (Modello *Unbounded Table*)**: lo stream di ingresso è visto come una **tabella illimitata** a cui vengono accodate continuamente nuove righe.
- Lo sviluppatore scrive **le stesse query batch-like** (DataFrame / Dataset / SQL) come se la tabella fosse statica.
- Sotto il cofano usa ancora un motore **micro-batch**, ma **non lo espone all'utente** e applica **esecuzione incrementale**:
  - **Non materializza l'intera tabella di input**!
  - Aggiorna **incrementalmente** i risultati all'arrivo di nuovi elementi, mantenendo solo il **minimo stato intermedio necessario** per aggiornare la *Result Table*.

#### Esempio Word Count in Structured Streaming (Slides 23–25)
```java
SparkSession spark = SparkSession.builder()
        .master("local[4]")
        .appName("StructuredStreamingWordCount")
        .getOrCreate();

// Unbounded Table con una colonna "value" (una riga per linea ricevuta)
Dataset<Row> lines = spark.readStream()
        .format("socket")
        .option("host", socketHost)
        .option("port", socketPort)
        .load();

// Conversione a Dataset<String> e split in parole
Dataset<String> words = lines
        .as(Encoders.STRING())
        .flatMap((FlatMapFunction<String, String>) x -> Arrays.asList(x.split(" ")).iterator(),
                 Encoders.STRING());

// Aggregazione come in batch!
Dataset<Row> wordCounts = words.groupBy("value").count();

// Avvio della StreamingQuery
StreamingQuery query = wordCounts.writeStream()
        .outputMode("update") // "complete" | "update" | "append"
        .format("console")
        .start();

query.awaitTermination();
```

#### Output Modes della Result Table (Slide 22)

| Output Mode | Cosa restituisce ad ogni trigger | Caso d'uso tipico & Compatibilità |
| :--- | :--- | :--- |
| **`complete`** | L'**intera Result Table** aggiornata | Riscrittura periodica del risultato completo su file / console. Supportata solo per query con **aggregazioni**. |
| **`append`** | **Solo le nuove righe aggiunte** alla Result Table dall'ultimo trigger (righe che non cambieranno mai più) | Query senza aggregazioni (`select`, `filter`, `map`) oppure aggregazioni su finestre in Event Time **con watermark** (emette una finestra solo quando è finalizzata). |
| **`update`** | **Solo le righe modificate/aggiornate** nella Result Table dall'ultimo trigger | Aggiornamento incrementale di risultati salvati in un **database** (upsert) o log delle variazioni; equivale ad `append` se non ci sono aggregazioni. |

---

### 4.5 Time in Stream Processing, Event Time & Late Data (Slides 28–36)

#### Perché il tempo è un problema nei sistemi distribuiti
Molti operatori dipendono dal tempo (es. le finestre), ma in un ambiente distribuito **i nodi del cluster, le sorgenti e i sink hanno clock locali diversi e non sincronizzati**.

Si distinguono due nozioni di tempo:
1. **Processing Time**: il *wall clock* del nodo che sta elaborando il dato. Semplice, ma **non deterministico** (dipende dal carico di rete, dal nodo, dal momento del replay).
2. **Event Time**: il timestamp **allegato al dato dalla sorgente** al momento della sua generazione.
   - **Deterministico**: in caso di *replay*, gli event time non cambiano e producono esattamente gli **stessi risultati**.
   - Impostato dall'applicazione e indipendente dal runtime.

#### Il Problema dei Late Data & L'Approccio *Retraction*
Con l'Event Time sorge una difficoltà fondamentale: **in teoria non sappiamo mai quando abbiamo ricevuto tutti i dati fino a un certo istante $t$** (dati da sorgenti diverse possono arrivare *out-of-order* o in ritardo → bisognerebbe aspettare all'infinito!).

**Come gestisce i late data Structured Streaming**:
1. **Retraction (Ritrattazione)**:
   - Emette risultati non appena arrivano nuovi dati.
   - Mantiene lo **stato intermedio degli aggregati parziali** delle finestre per un certo periodo.
   - Se arriva un dato in ritardo (es. evento `12:04 dog` che arriva alle `12:11` nelle slide 35–36, con finestre da 10 min e slide da 5 min), aggiorna retroattivamente il conteggio della vecchia finestra (`12:00–12:10 dog: 3 → 4`), **ritrattando** il vecchio risultato.
2. **Scarto oltre una soglia (*Watermarking* & Garbage Collection dello stato)**:
   - Per evitare che lo stato cresca all'infinito in memoria, dopo una soglia di ritardo massimo configurata (**Watermark**), i dati "troppo vecchi" vengono **scartati** e Spark può fare **garbage collection** dello stato intermedio delle finestre scadute.

```java
Dataset<Row> windowedCounts = events
        .withWatermark("eventTime", "10 minutes")
        .groupBy(
                functions.window(col("eventTime"), "10 minutes", "5 minutes"),
                col("word")
        )
        .count();
```

---

## 5. Regole d'Oro & Trappole Comuni (Lab & Esame)

1. **Un solo `SparkContext` per JVM**: non creare mai due `JavaSparkContext` o due `SparkSession` attive contemporaneamente nello stesso processo; chiudi sempre con `sc.close()` o `spark.stop()`.
2. **Transformations lazy**: se scrivi `rdd.map(...)` o `df.filter(...)` senza chiamare un'**Action** (`collect`, `reduce`, `count`, `show`, `write`, `start`), **non viene eseguito nulla**.
3. **Cache solo se riusato**: se esegui più action sullo stesso RDD/DataFrame (o in un ciclo iterativo), chiama `.cache()` / `.persist(...)` prima della prima action per evitare il ricalcolo completo dalla sorgente.
4. **Java vs Scala nelle espressioni di colonna**: nelle slide `col("salary") + 10` è sintassi Scala; in **Java** si usa `col("salary").plus(10)`, `.minus(...)`, `.multiply(...)`, `.gt(...)`, `.lt(...)`, `.equalTo(...)`.
5. **`local[n]` nei receiver DStream**: con un receiver (es. `socketTextStream`), non usare mai `local` o `local[1]` (altrimenti l'unico thread è occupato dal receiver e nessun dato viene processato!): usa almeno **`local[2]`** (meglio `local[4]`).
6. **Finestre DStream**: `windowLength` e `slideDuration` **devono essere multipli interi** del `batchDuration` di `JavaStreamingContext`.
7. **`updateStateByKey` richiede checkpointing**: senza `ssc.checkpoint("dir")` Spark lancia un'eccezione a runtime.
8. **Output Mode `append` con aggregazioni**: in Structured Streaming, `outputMode("append")` su una query con `groupBy` funziona **solo se definisci un `withWatermark(...)`** su una colonna di Event Time (altrimenti Spark non può garantire che una riga aggregata non verrà più modificata e richiede `"complete"` o `"update"`).
9. **Esecuzione su Java 17 / 21 (Windows)**: Apache Spark `4.3.0` richiede **Java 17** (o 21) con i flag JVM `--add-opens=...` (vedi [`spark/README.md`](../README.md) o usa `.\spark\run-spark.ps1`).
10. **Hostname Windows con underscore (`_`)**: se il nome del PC contiene `_`, Spark lancia `Invalid Spark URL`. Imposta sempre `.config("spark.driver.host", "127.0.0.1")` e `.config("spark.driver.bindAddress", "127.0.0.1")` (o la variabile d'ambiente `SPARK_LOCAL_IP=127.0.0.1`).
11. **`left_outer` / `full_outer` join + `coalesce(..., lit(0))`**: quando confronti due tabelle (es. depositi vs prelievi in `Bank`), un `inner` join scarta le chiavi presenti in una sola tabella; usa `outer`/`left_outer` e `coalesce(col(...), lit(0))` prima di sottrarre.
12. **Più `StreamingQuery` concorrenti**: non chiamare `q1.awaitTermination()` prima di aver avviato `q2`, altrimenti `q2` non parte mai; avvia tutte le query e poi chiama **`spark.streams().awaitAnyTermination()`**.
13. **Stream–Static Join senza ricalcoli**: se lo stream fa `join` con un DataFrame batch (es. `topProducts` in Eval 2025 o `cities` in Eval 2022), chiama **`.cache()`** sul DataFrame statico prima di `.start()`.
14. **Solo righe modificate in streaming**: la richiesta *"showing only the results that changed since the last evaluation"* corrisponde a **`.outputMode("update")`** (per `writeStream()`).
