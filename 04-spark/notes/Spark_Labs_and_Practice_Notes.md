# Apache Spark — Appunti su Laboratori ed Esercitazioni d'Esame (Lab 1–2 & Eval 2022–2025)

> Compendio pratico di tutti gli esercizi di laboratorio e delle prove di valutazione passate nella cartella `spark/`:
> - **Lab 1** ([`NSDS26_spark_lab.pdf`](../labs/lab1/slides/NSDS26_spark_lab.pdf)): `Bank`, `FriendsComputation`, `EventEnrichment`, `Cities` (Eval 2022)
> - **Eval 2022** ([`2022/`](../evaluations/eval-2022/)): `Cities` (Batch + Iterativo + Streaming)
> - **Eval 2023** ([`NSDS23_spark_eval.pdf`](../evaluations/eval-2023/slides/NSDS23_spark_eval.pdf)): `SparkGroupXX` (Profs, Courses, Videos & Visualizations)
> - **Eval 2024** ([`NSDS24_spark_eval.pdf`](../evaluations/eval-2024/slides/NSDS24_spark_eval.pdf)): `WebAccessAnalysisGroupXX` (Web Access Log & Stream)
> - **Lab 2 / Eval 2025** ([`NSDS25_spark_eval.pdf`](../evaluations/eval-2025/slides/NSDS25_spark_eval.pdf)): `ProductAnalyticsXX` (Products, Historical Purchases & Stream)
>
> Per la teoria delle lezioni consulta [`Spark_Lecture_Notes.md`](./Spark_Lecture_Notes.md).

---

## 1. Mappa Comparativa di Tutti i Laboratori e le Prove (2022–2025)

| Esercizio / Anno | Dataset Statici | Dataset Streaming | Pattern Principali | Cosa Cachare (`.cache()`) |
| :--- | :--- | :--- | :--- | :--- |
| **Lab 1 — Ex 1 (`Bank`)** | `deposits.csv`, `withdrawals.csv` | — | Aggregazioni, Top-1 / `max_by`, **`full_outer` join + `coalesce`**, ordinamento | `withdrawals`, risultato Q1, `balances` (usato in Q3 e Q4) |
| **Lab 1 — Ex 2 (`FriendsComputation`)** | `friends.csv` `(person, friend)` | — | **Iterazione fino a fixpoint** (chiusura transitiva), self-join con alias `.as("l")` / `.as("r")` | `step` / `next` ad ogni iterazione (con `unpersist()` del passo precedente) |
| **Lab 1 — Ex 3 (`EventEnrichment`)** | `product_classification.csv` | `socket` → **`rate`** | Stream–Static join, finestra scorrevole `30s / 5s`, `outputMode("update")` | `productsClassification` |
| **Eval 2022 (`Cities`)** | `cities_population.csv`, `cities_regions.csv` | `bookings` (`rate`, `value % 3500`) | Join statico, multi-aggregazione (`count` + `max`), **loop iterativo** fino a 100M, finestra `30s / 5s` | `citiesPopulationRegions`, `population` ad ogni anno del `while` |
| **Eval 2023 (`SparkGroupXX`)** | `profs.csv`, `courses.csv`, `videos.csv` | `visualizations` (`rate`, `value % 3000`) | Join statici, finestra `1 min / 10s`, ratio streaming/statico, **2 StreamingQuery** | `courses`, `videos`, `videoStudents` |
| **Eval 2024 (`WebAccessAnalysisGroupXX`)** | `web_access_log.csv` | `streamingData` (`rate`, `1..100`) | Top-5, join Top-5 con batch e stream, finestra `10s / 4s`, differenza batch vs finestra, **2 StreamingQuery** | `accessLog`, `popularPages` |
| **Lab 2 / Eval 2025 (`ProductAnalyticsXX`)** | `products.csv`, `historicalPurchases.csv` | `purchasesStream` (`rate`, `Product`, `Quantity`) | Top-5 su `sum(Quantity)`, revenue, finestra `15s / 5s` su `sum(Quantity)`, differenza batch vs finestra, **schema esatto** | `topProducts` |

> **Regola universale degli Evaluation Lab**:
> 1. *"limit unnecessary recomputations as much as possible!"* → chiama `.cache()` su **ogni DataFrame statico (o risultato batch) riusato in più query o nei micro-batch streaming**.
> 2. *"write the results on the console, showing only the results that changed since the last evaluation"* → usa sempre **`.outputMode("update")`** con **`.format("console")`**.

---

## 2. Lab 1 — Esercizi Fondamentali

### 2.1 Exercise 1 — Bank ([`Bank.java`](../labs/lab1/src/main/java/it/polimi/nsds/spark/lab/bank/Bank.java))

- **Input**: `deposits.csv` e `withdrawals.csv` senza header, schema `(person: String, account: String, amount: Int)`.
- **Query richieste**:
  - **Q1**: Totale prelievi per persona.
  - **Q2**: Persona con il massimo totale di prelievi.
  - **Q3**: Conti con saldo negativo (`deposits - withdrawals < 0`).
  - **Q4**: Tutti i conti ordinati per saldo decrescente.

#### Soluzione di riferimento (con caching corretto)
```java
withdrawals.cache(); // usato in Q1 e nel calcolo saldi

// Q1: totale prelievi per persona (cachato perché riusato in Q2!)
Dataset<Row> totalWithdrawalsPerPerson = withdrawals
        .groupBy("person")
        .agg(sum("amount").alias("totalWithdrawals"))
        .cache();
totalWithdrawalsPerPerson.show();

// Q2: persona con massimo totale prelievi (senza ricalcolare Q1)
Dataset<Row> maxWithdrawal = totalWithdrawalsPerPerson
        .agg(max("totalWithdrawals").alias("maxVal"));
totalWithdrawalsPerPerson
        .join(maxWithdrawal, col("totalWithdrawals").equalTo(col("maxVal")))
        .select("person", "totalWithdrawals")
        .show();
// Alternativa rapida (se non interessano eventuali ex-aequo):
// totalWithdrawalsPerPerson.orderBy(col("totalWithdrawals").desc()).limit(1).show();

// Saldi per conto (cachato perché riusato in Q3 e Q4!)
Dataset<Row> depPerAcc = deposits.groupBy("account").agg(sum("amount").alias("totalDeposits"));
Dataset<Row> withPerAcc = withdrawals.groupBy("account").agg(sum("amount").alias("totalWithdrawals"));

Dataset<Row> balances = depPerAcc
        .join(withPerAcc, depPerAcc.col("account").equalTo(withPerAcc.col("account")), "full_outer")
        .select(
                coalesce(depPerAcc.col("account"), withPerAcc.col("account")).alias("account"),
                coalesce(col("totalDeposits"), lit(0))
                        .minus(coalesce(col("totalWithdrawals"), lit(0)))
                        .alias("balance")
        )
        .cache();

// Q3: conti con saldo negativo
balances.filter(col("balance").lt(0)).show();

// Q4: tutti i conti in ordine decrescente di saldo
balances.orderBy(col("balance").desc()).show();
```

#### Errori / trappole viste nel tutorial (`labs/tutorial/.../Bank.java`)
- **Fare `inner` join tra `deposits` e `withdrawals`**: un conto con soli prelievi e zero depositi sparirebbe completamente dal risultato di Q3! Serve `full_outer` + `coalesce(..., lit(0))`.
- **Usare `.sum("amount").alias("total_amount")`**: `.alias(...)` chiamato su un `Dataset<Row>` assegna un **alias alla tabella**, **non** rinomina la colonna `sum(amount)`. Per rinominare una colonna si usa `.agg(sum("amount").alias("total_amount"))` oppure `.withColumnRenamed("sum(amount)", "total_amount")`.
- **Ricalcolare `withdrawals.groupBy("person").sum("amount")` in Q2**: spreca lavoro; conviene cachare Q1 e riusarlo.

---

### 2.2 Exercise 2 — Friends Transitive Closure ([`FriendsComputation.java`](../labs/lab1/src/main/java/it/polimi/nsds/spark/lab/friends/FriendsComputation.java))

- **Input**: `friends.csv` `(person: String, friend: String)` (es. `P1,P2`, `P2,P3`, ...).
- **Obiettivo**: algoritmo iterativo per calcolare la **chiusura transitiva** (amici degli amici di ...).

#### Pattern iterativo a punto fisso (*fixpoint*)
```java
Dataset<Row> step = input.cache();
long size = step.count();

while (true) {
    Dataset<Row> left = step.as("l");
    Dataset<Row> right = step.as("r");

    Dataset<Row> newPairs = left
            .join(right, col("l.friend").equalTo(col("r.person")))
            .select(col("l.person").alias("person"), col("r.friend").alias("friend"));

    Dataset<Row> next = step.union(newPairs).distinct().cache();
    long newSize = next.count();

    step.unpersist(); // libera la RAM dell'iterazione precedente!
    step = next;

    if (newSize == size) {
        break;
    }
    size = newSize;
}
step.show();
```

#### Punti di attenzione
1. **Self-join con alias**: senza `.as("l")` e `.as("r")`, Spark non riesce a disambiguare le colonne `person` e `friend` nello stesso DataFrame.
2. **Ordine di `cache()`, `count()` e `unpersist()`**:
   - Prima chiama `.cache()` su `next`.
   - Poi chiama `next.count()` (action che materializza `next` in cache).
   - Solo **dopo** libera il vecchio `step.unpersist()` (altrimenti `next` non è ancora stato materializzato e rischia di perdere la cache del genitore).
3. **Cicli nel grafo**: se `A -> B` e `B -> A`, la chiusura produce anche `(A, A)`. Se la consegna chiede di escludere self-loop, aggiungere `.filter(col("person").notEqual(col("friend")))`.
4. **Lineage lungo**: su molte iterazioni, il piano Catalyst può crescere molto; in scenari reali con molte iterazioni si può usare `next.localCheckpoint()` (o passare a RDD), ma sui dataset dei lab `cache()` + `unpersist()` è sufficiente.

---

### 2.3 Exercise 3 — Event Enrichment ([`EventEnrichment.java`](../labs/lab1/src/main/java/it/polimi/nsds/spark/lab/enrichment/EventEnrichment.java))

- **Input**: `product_classification.csv` `(product: String, classification: String)` con prodotti `1..N` (es. `1,computer`, `2,phone`, ...).
- **Consegna Lab 1**:
  1. Sostituire la sorgente `socket` con **`rate`**.
  2. Contare i prodotti per ciascuna `classification` in una finestra di **30 secondi**, slide **5 secondi**.

#### Soluzione corretta
```java
Dataset<Row> inStream = spark
        .readStream()
        .format("rate")
        .option("rowsPerSecond", 10)
        .load()
        .withColumn("value", col("value").mod(10).plus(1).cast("string"))
        .withWatermark("timestamp", "1 minute");

Dataset<Row> productsClassification = spark
        .read()
        .option("header", "false")
        .option("delimiter", ",")
        .schema(productClassificationSchema)
        .csv(filePath + "files/enrichment/product_classification.csv")
        .cache();

StreamingQuery query = inStream
        .join(productsClassification, inStream.col("value").equalTo(productsClassification.col("product")))
        .groupBy(
                col("classification"),
                window(col("timestamp"), "30 seconds", "5 seconds")
        )
        .count()
        .writeStream()
        .outputMode("update")
        .format("console")
        .option("truncate", "false")
        .start();

query.awaitTermination();
spark.close();
```

#### Bug da notare nella bozza di `lab1/EventEnrichment.java`
1. **Mancava `query.awaitTermination()`**: chiamando `.start()` e subito dopo `spark.close()`, la JVM si chiude prima che venga elaborato qualsiasi micro-batch!
2. **Sorgente ancora `socket` senza `timestamp`**: il formato `socket` produce solo la colonna `value` (a meno di `.option("includeTimestamp", "true")`), quindi `window(col("timestamp"), ...)` fallirebbe; passando a `format("rate")`, `timestamp` è già presente.
3. **Mancava `.cache()` su `productsClassification`**: il CSV verrebbe riletto a ogni micro-batch.

---

## 3. Eval Lab 2022 — Cities

- **Slide**: [`NSDS26_spark_lab.pdf`](../labs/lab1/slides/NSDS26_spark_lab.pdf) (slide 5–7)
- **File**: [`evaluations/eval-2022/.../Cities.java`](../evaluations/eval-2022/src/main/java/it/polimi/nsds/spark/lab/cities/Cities.java) e [`lab1/.../Cities.java`](../labs/lab1/src/main/java/it/polimi/nsds/spark/lab/cities/Cities.java)
- **Dataset**:
  - `cities_regions.csv` `(city, region)` — separatore `;`, header `true`.
  - `cities_population.csv` `(id, city, population)` — separatore `;`, header `true`.
  - `bookings` (stream `rate`, 100 righe/s, `value = value % 3500`, rappresenta `id` della città).

### Analisi Query per Query

1. **Pre-join cachato (fondamentale!)**:
   ```java
   Dataset<Row> citiesPopulationRegions = citiesPopulation
           .join(citiesRegions, "city")
           .cache();
   ```
   Evita di ripetere il join in Q1, Q2 e in ogni micro-batch di Q4.

2. **Q1 — Popolazione totale per regione**:
   ```java
   Dataset<Row> q1 = citiesPopulationRegions
           .groupBy("region")
           .agg(sum("population").alias("totalPopulation"));
   q1.show();
   ```

3. **Q2 — Numero di città e popolazione della città più popolosa per regione**:
   ```java
   Dataset<Row> q2 = citiesPopulationRegions
           .groupBy("region")
           .agg(
                   count("city").alias("numCities"),
                   max("population").alias("maxPopulation")
           );
   q2.show();
   ```
   > **Nota**: si calcolano entrambe le metriche in **un solo `groupBy` + `agg(...)`**, evitando il doppio `groupBy` + `join` visto in `lab1/Cities.java`.

4. **Q3 — Evoluzione iterativa anno per anno fino a > 100M abitanti**:
   - Regola: città con `> 1000` abitanti → `+1%`; città con `< 1000` abitanti → `-1%`; arrotondamento all'intero più vicino.
   - **Versione pulita con `JavaRDD<Long>`** (veloce e priva di overflow):
     ```java
     JavaRDD<Long> population = citiesPopulation
             .toJavaRDD()
             .map(r -> (long) r.getInt(2))
             .cache();

     long totPop = population.reduce(Long::sum);
     int year = 0;

     while (totPop <= 100_000_000L) {
         year++;
         JavaRDD<Long> nextPop = population
                 .map(p -> {
                     if (p > 1000) return Math.round(p * 1.01);
                     if (p < 1000) return Math.round(p * 0.99);
                     return p;
                 })
                 .cache();
         totPop = nextPop.reduce(Long::sum);
         population.unpersist();
         population = nextPop;
         System.out.println("Year: " + year + ", total population: " + totPop);
     }
     ```
   - **Alternativa DataFrame nativa** (senza `MapFunction` / `RowFactory`):
     ```java
     Dataset<Row> popDf = citiesPopulation.select(col("population").cast("long")).cache();
     // nel while:
     Dataset<Row> nextDf = popDf.select(
             when(col("population").gt(1000), round(col("population").multiply(1.01)).cast("long"))
             .when(col("population").lt(1000), round(col("population").multiply(0.99)).cast("long"))
             .otherwise(col("population"))
             .alias("population")
     ).cache();
     ```

5. **Q4 — Prenotazioni per regione in finestra 30s, slide 5s**:
   ```java
   Dataset<Row> bookingsWithWm = bookings.withWatermark("timestamp", "1 minute");

   StreamingQuery q4 = citiesPopulationRegions
           .join(bookingsWithWm, citiesPopulationRegions.col("id").equalTo(bookingsWithWm.col("value")))
           .groupBy(
                   col("region"),
                   window(col("timestamp"), "30 seconds", "5 seconds")
           )
           .agg(count("*").alias("numBookings"))
           .writeStream()
           .outputMode("update")
           .format("console")
           .option("truncate", "false")
           .start();
   q4.awaitTermination();
   ```

### Bug trovati nelle versioni esistenti di `Cities.java`
- In [`evaluations/eval-2022/.../Cities.java`](../evaluations/eval-2022/src/main/java/it/polimi/nsds/spark/lab/cities/Cities.java):
  1. **Q1**: `.sum("population").alias("TotalPopulation")` rinomina il DataFrame, non la colonna.
  2. **Q3**: manca il ramo `< 1000` (`-1%`) — tutte le città venivano incrementate dell'1%!
  3. **Q3**: `population.reduce(Integer::sum)` viene eseguito due volte prima del primo `map`, stampando `Year: 1` con la popolazione iniziale non evoluta, e manca `.unpersist()`.
- In [`lab1/.../Cities.java`](../labs/lab1/src/main/java/it/polimi/nsds/spark/lab/cities/Cities.java):
  1. **Caching**: manca `citiesPopulation.join(citiesRegions, "city").cache()` (il join viene ripetuto in Q1, Q2, Q4).
  2. **Q2**: fa due `groupBy` e un `join` invece di un singolo `groupBy().agg(count, max)`.
  3. **Q3**: stampa `Year: 1` con il vecchio `totPop` prima di aver applicato l'evoluzione del primo anno, e manca `unpersist()`.

---

## 4. Eval Lab 2023 — Courses, Profs & Videos

- **Slide**: [`NSDS23_spark_eval.pdf`](../evaluations/eval-2023/slides/NSDS23_spark_eval.pdf)
- **File**: [`evaluations/eval-2023/.../SparkGroupXX.java`](../evaluations/eval-2023/src/main/java/it/polimi/nsds/spark/SparkGroupXX.java)
- **Dataset**:
  - `profs.csv` `(prof_name, course_name)`
  - `courses.csv` `(course_name, course_hours, course_students)`
  - `videos.csv` `(video_id, video_duration, course_name)`
  - `visualizations` (`rate`, 10 righe/s, `value = value % 3000` → `video_id`).

### Analisi Query per Query

1. **Caching**: `courses.cache()` (usato in Q1 e Q3), `videos.cache()` (usato in Q2 e Q3), e il join statico `videoStudents` (usato ad ogni micro-batch di Q3).
2. **Q1 — Ore totali di lezione per professore**:
   ```java
   Dataset<Row> q1 = profs
           .join(courses, "course_name")
           .groupBy("prof_name")
           .agg(sum("course_hours").alias("total_hours"));
   q1.show();
   ```
3. **Q2 — Visualizzazioni (o durata totale) per corso su finestra 1 minuto, slide 10 secondi**:
   > **Attenzione**: le slide dicono *"total number of visualizations"* (`count("*")`), mentre il commento nel file starter Java dice *"total duration of all the visualizations"* (`sum("video_duration")`). In sede d'esame attenersi sempre al testo ufficiale / chiarimento del docente; la struttura della query è identica:
   ```java
   Dataset<Row> visWithWm = visualizations.withWatermark("timestamp", "2 minutes");

   Dataset<Row> q2Df = videos
           .join(visWithWm, col("video_id").equalTo(col("value")))
           .groupBy(
                   col("course_name"),
                   window(col("timestamp"), "1 minute", "10 seconds")
           )
           .agg(sum("video_duration").alias("total_duration")); // oppure count("*").alias("total_visualizations")
   ```
4. **Q3 — Rapporto tra visualizzazioni totali di un video e studenti del relativo corso**:
   ```java
   Dataset<Row> videoStudents = videos
           .join(courses, "course_name")
           .select("video_id", "course_students")
           .cache();

   Dataset<Row> visualizationsPerVideo = visualizations
           .groupBy(col("value").alias("video_id"))
           .agg(count("*").alias("num_visualizations"));

   StreamingQuery q3 = visualizationsPerVideo
           .join(videoStudents, "video_id")
           .withColumn("ratio", col("num_visualizations").divide(col("course_students")))
           .select("video_id", "num_visualizations", "course_students", "ratio")
           .writeStream()
           .outputMode("update")
           .format("console")
           .start();
   ```
   - **Nota sulla divisione**: in Spark SQL `Column.divide(...)` restituisce automaticamente `DOUBLE` (non troncato a intero come `/` in Java!). Con ANSI mode di Spark 4, se `course_students` potesse essere `0` conviene filtrare o usare `try_divide`.
   - **Terminazione multi-query**: avviare sia `q2` sia `q3` con `.start()`, poi attendere con `spark.streams().awaitAnyTermination()`.

---

## 5. Eval Lab 2024 — Web Access Analysis

- **Slide**: [`NSDS24_spark_eval.pdf`](../evaluations/eval-2024/slides/NSDS24_spark_eval.pdf)
- **File**: [`evaluations/eval-2024/.../WebAccessAnalysisGroupXX.java`](../evaluations/eval-2024/src/main/java/it/polimi/nsds/eval/WebAccessAnalysisGroupXX.java)
- **Dataset**:
  - `web_access_log.csv` `(UserID, PageURL, AccessTime, Duration)` (con header, `inferSchema=true`).
  - `streamingData` (`rate`, 100 righe/s, `value` random in `1..100`).

### Analisi Query per Query

1. **Caching & Watermark**:
   - `accessLog.cache()` → riusato in **Q1** e **Q2**.
   - `streamingData = streamingData.withWatermark("timestamp", "10 minutes");` → **ricordarsi di riassegnare** (i `Dataset` sono immutabili!).
   - `popularPages.cache()` → riusato in **Q2**, **Q3** e **Q4**.

2. **Q1 — Top 5 pagine più visitate**:
   ```java
   Dataset<Row> popularPages = accessLog
           .groupBy("PageURL")
           .agg(count("*").alias("NumOfVisits"))
           .orderBy(col("NumOfVisits").desc())
           .limit(5)
           .cache();
   popularPages.show();
   ```

3. **Q2 — Numero di accessi di ogni utente alle top 5 pagine**:
   ```java
   Dataset<Row> accessesPerUser = accessLog
           .join(popularPages, "PageURL")
           .groupBy(col("UserID"), col("PageURL"))
           .agg(count("*").alias("NumOfVisitPerUserPerPage"));
   accessesPerUser.show();
   ```

4. **Q3 — Visite alle top 5 pagine nello stream (finestra 10s, slide 4s)**:
   ```java
   Dataset<Row> windowedCounts = popularPages
           .join(streamingData, col("PageURL").equalTo(col("value")))
           .groupBy(
                   window(col("timestamp"), "10 seconds", "4 seconds"),
                   col("PageURL")
           )
           .agg(count("*").alias("NumberOfStreamAccesses"));

   StreamingQuery query3 = windowedCounts
           .writeStream()
           .outputMode("update")
           .format("console")
           .start();
   ```

5. **Q4 — Differenza tra visite batch e visite in ogni finestra per pagina**:
   ```java
   Dataset<Row> comparison = popularPages
           .join(windowedCounts, "PageURL")
           .withColumn("difference", col("NumOfVisits").minus(col("NumberOfStreamAccesses")));

   StreamingQuery query4 = comparison
           .writeStream()
           .outputMode("update")
           .format("console")
           .start();

   spark.streams().awaitAnyTermination();
   ```

### Lezioni apprese dai bug reali incontrati su Eval 2024
1. **`col("A").minus("B")` è un bug!** `Column.minus(Object)` interpreta una `String` come **costante letterale** `"B"` e non come colonna! In Spark 4 lancia `SparkNumberFormatException: [CAST_INVALID_INPUT]`. Scrivere sempre **`col("A").minus(col("B"))`** (vale anche per `plus`, `multiply`, `divide`, `equalTo`, `gt`, `lt`).
2. **`streamingData.withWatermark(...)` senza riassegnazione è un no-op**: anche se lo starter aveva quella riga senza assegnazione, va corretta in `streamingData = streamingData.withWatermark(...)`.
3. **`accessLog.cache()`**: è facile ricordarsi di cachare solo `popularPages` e dimenticare `accessLog`, che però è letto sia da Q1 che da Q2.
4. **Non si può fare `.cache()` su `windowedCounts`**: i DataFrame streaming non supportano `cache()` / `persist()`. Ogni `writeStream().start()` esegue la propria query; l'ottimizzazione si fa cachando i DataFrame **statici** (`popularPages`).

---

## 6. Lab 2 / Eval Lab 2025 — Product Analytics

- **Slide**: [`NSDS25_spark_eval.pdf`](../evaluations/eval-2025/slides/NSDS25_spark_eval.pdf)
- **File**: [`evaluations/eval-2025/.../ProductAnalyticsXX.java`](../evaluations/eval-2025/src/main/java/it/polimi/nsds/eval/ProductAnalyticsXX.java) e [`lab2/.../ProductAnalyticsXX.java`](../labs/lab2/src/main/java/it/polimi/nsds/eval/ProductAnalyticsXX.java)
- **Dataset**:
  - `products.csv` `(ProductID, Category, Price)`
  - `historicalPurchases.csv` `(ProductID, Quantity)`
  - `purchasesStream` (`rate`, 5 righe/s → `(timestamp, Product, Quantity)`).

### Analisi Query per Query (con focus sugli schemi richiesti!)

In Eval 2025 le slide specificano **esplicitamente lo schema esatto di output** per ogni query: controllare sempre nomi e ordine delle colonne con `.select(...)`!

1. **Q1 — Top 5 prodotti per quantità totale** → schema: `(ProductID, totalQuantity)`:
   ```java
   Dataset<Row> topProducts = historicalPurchases
           .groupBy("ProductID")
           .agg(sum(col("Quantity")).alias("totalQuantity"))
           .orderBy(col("totalQuantity").desc())
           .limit(5)
           .cache(); // riusato in Q2, Q3, Q4!
   topProducts.show();
   ```
   *(Nota: `historicalPurchases` è usato solo qui, quindi non ha bisogno di `.cache()`; il vero punto di riuso è `topProducts`.)*

2. **Q2 — Revenue per prodotto top** → schema: `(Category, ProductID, totalRevenue)`:
   ```java
   Dataset<Row> revenue = topProducts
           .join(products, "ProductID")
           .withColumn("totalRevenue", col("totalQuantity").multiply(col("Price")))
           .select(col("Category"), col("ProductID"), col("totalRevenue"));
   revenue.show();
   ```

3. **Q3 — Quantità acquistata per prodotto top in finestra 15s, slide 5s** → schema: `(window, Product, streamQuantity)`:
   ```java
   purchasesStream = purchasesStream.withWatermark("timestamp", "10 minutes");

   Dataset<Row> windowed = topProducts
           .join(purchasesStream, col("ProductID").equalTo(col("Product")))
           .groupBy(
                   window(col("timestamp"), "15 seconds", "5 seconds"),
                   col("Product")
           )
           .agg(sum(col("Quantity")).alias("streamQuantity"));

   StreamingQuery windowQuery = windowed.writeStream()
           .outputMode("update")
           .format("console")
           .option("truncate", "false")
           .start();
   ```

4. **Q4 — Differenza storico vs finestra** → schema: `(window, Product, totalQuantity, streamQuantity, difference)`:
   ```java
   Dataset<Row> diff = windowed
           .join(topProducts, col("Product").equalTo(col("ProductID")))
           .withColumn("difference", col("totalQuantity").minus(col("streamQuantity")))
           .select(
                   col("window"),
                   col("Product"),
                   col("totalQuantity"),
                   col("streamQuantity"),
                   col("difference")
           );

   StreamingQuery windowedDiff = diff.writeStream()
           .outputMode("update")
           .format("console")
           .option("truncate", "false")
           .start();

   spark.streams().awaitAnyTermination();
   spark.close();
   ```

> **Tip**: `.option("truncate", "false")` nel sink `console` permette di leggere per intero gli estremi `[start, end]` della colonna `window`!

---

## 7. Checklist Rapida pre-Consegna & Troubleshooting Ambiente

### Checklist sul codice Java (Evaluation Lab)
- [ ] **Nome file, classe e commento in testa**: rinomina `...XX.java` con il numero di gruppo e scrivi numero gruppo + nomi membri in cima al file.
- [ ] **Schemi e nomi colonne**: verifica che i nomi e l'ordine delle colonne coincidano con le slide (usa `.alias(...)` dentro `.agg(...)` e `.select(...)` finale).
- [ ] **Caching mirato**: `.cache()` su tutti i DataFrame **statici** usati ≥ 2 volte o in join con uno stream; **mai** `.cache()` su un DataFrame streaming.
- [ ] **Immutabilità**: riassegna sempre `df = df.withWatermark(...)`, `df = df.withColumn(...)`, `df = df.filter(...)`.
- [ ] **Operazioni tra colonne**: usa sempre `col("a").minus(col("b"))` / `.multiply(col("b"))` / `.divide(col("b"))` (mai una `String` nuda come secondo argomento!).
- [ ] **Join completi quando servono**: se una chiave può mancare in uno dei due dataset (es. `Bank` Q3/Q4), usa `"full_outer"` / `"left_outer"` + `coalesce(..., lit(0))`.
- [ ] **Loop iterativi**: `.cache()` prima dell'action (`count`/`reduce`), poi `.unpersist()` del DataFrame/RDD del passo precedente; controlla bene condizioni di bordo (`<`, `==`, `>`) e quando incrementi/stampi il contatore di iterazione.
- [ ] **Streaming**: imposta `outputMode("update")`, `format("console")`, `option("truncate", "false")`, avvia **tutte** le `StreamingQuery` prima di attendere, poi usa `spark.streams().awaitAnyTermination()` e infine `spark.close()`.

### Troubleshooting Windows / IntelliJ / Spark 4.3

| Errore / Sintomo | Causa | Soluzione |
| :--- | :--- | :--- |
| `UnsatisfiedLinkError: NativeIO$Windows.access0` su `writeStream().start()` | La JVM non ha caricato `hadoop.dll` (`HADOOP_HOME` / `C:\hadoop\bin` non presenti nell'ambiente ereditato da IntelliJ) | Riavvia IntelliJ (e JetBrains Toolbox), oppure aggiungi alle VM options `-Djava.library.path=C:\hadoop\bin -Dhadoop.home.dir=C:\hadoop`, oppure usa `.\spark\run-spark.ps1` |
| `Invalid Spark URL: spark://HeartbeatReceiver@...` | Hostname Windows contenente underscore (`_`) | Aggiungi `.config("spark.driver.host", "127.0.0.1").config("spark.driver.bindAddress", "127.0.0.1")` oppure VM options `-Dspark.driver.host=127.0.0.1 -Dspark.driver.bindAddress=127.0.0.1` |
| `IllegalAccessError` / `InaccessibleObjectException` su Java 17/21 | Mancano i flag `--add-opens=...` | Usa `.\spark\run-spark.ps1` oppure copia i flag `--add-opens` da [`04-spark/README.md`](../README.md) nelle VM options di IntelliJ |
| `SparkNumberFormatException: [CAST_INVALID_INPUT]` in `minus`/`plus`/`multiply` | Passata una `String` invece di `col("...")` a un operatore di `Column` | Sostituisci `"colName"` con `col("colName")` |
| Micro-batch lentissimi in locale (`local[4]`) | Di default `spark.sql.shuffle.partitions = 200`, quindi ogni micro-batch schedula 200 task per ogni shuffle | In fase di test locale aggiungi `.config("spark.sql.shuffle.partitions", "4")` al `SparkSession.builder()` |
| Streaming query termina subito senza stampare nulla | Manca `query.awaitTermination()` o `spark.streams().awaitAnyTermination()` prima di `spark.close()` | Salva il riferimento `StreamingQuery` e chiama `awaitTermination()` / `awaitAnyTermination()` |
