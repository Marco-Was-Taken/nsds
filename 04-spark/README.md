# 04 — Apache Spark

Materials, notes, templates, official tutorial examples, labs, and past evaluation labs for the **Apache Spark** module of **NSDS (Politecnico di Milano)**.

## Structure

```text
04-spark/
├── pom.xml                       # Spark parent POM (Apache Spark 4.3.0, Scala 2.13)
├── lectures/
│   ├── spark_01_overview.pdf
│   ├── spark_02_batch.pdf
│   └── spark_03_stream.pdf
├── notes/
│   ├── Spark_Lecture_Notes.md
│   └── Spark_Labs_and_Practice_Notes.md
├── templates/                    # 8 reusable Java Spark templates + sample data
│   └── README.md
├── labs/
│   ├── tutorial/                 # Official tutorial examples (margara/NSDS_spark_tutorial)
│   ├── lab1/                     # Lab 1 (Bank, FriendsComputation, EventEnrichment, Cities) + NSDS26_spark_lab.pdf
│   └── lab2/                     # Lab 2 (ProductAnalyticsXX starter; PDF in evaluations/eval-2025/slides/)
└── evaluations/
    ├── pom.xml                   # Parent POM for eval-2022 .. eval-2025
    ├── README.md
    ├── eval-2022/                # Cities (PDF deduplicated → labs/lab1/slides/NSDS26_spark_lab.pdf)
    ├── eval-2023/                # Courses, Profs & Videos
    ├── eval-2024/                # Web Access Analysis
    └── eval-2025/                # Product Analytics (canonical NSDS25_spark_eval.pdf)
```

## Notes & Templates

- **Lecture Notes**: [`notes/Spark_Lecture_Notes.md`](./notes/Spark_Lecture_Notes.md)
- **Labs & Practice Notes (Lab 1–2, Eval 2022–2025)**: [`notes/Spark_Labs_and_Practice_Notes.md`](./notes/Spark_Labs_and_Practice_Notes.md)
- **Templates Index**: [`templates/README.md`](./templates/README.md)
- **Evaluations Index**: [`evaluations/README.md`](./evaluations/README.md)

## Build & Run (Reference)

Compile all Spark modules with JDK 17 (recommended for Spark 4.3.0; JDK 21 also works):

```bash
mvn -f 04-spark/pom.xml test-compile
```

When running Spark 4.3.0 on JDK 17/21, pass the standard `--add-opens` JVM options:

```text
--add-opens=java.base/java.lang=ALL-UNNAMED --add-opens=java.base/java.lang.invoke=ALL-UNNAMED --add-opens=java.base/java.lang.reflect=ALL-UNNAMED --add-opens=java.base/java.io=ALL-UNNAMED --add-opens=java.base/java.net=ALL-UNNAMED --add-opens=java.base/java.nio=ALL-UNNAMED --add-opens=java.base/java.util=ALL-UNNAMED --add-opens=java.base/java.util.concurrent=ALL-UNNAMED --add-opens=java.base/java.util.concurrent.atomic=ALL-UNNAMED --add-opens=java.base/jdk.internal.ref=ALL-UNNAMED --add-opens=java.base/sun.nio.ch=ALL-UNNAMED --add-opens=java.base/sun.nio.cs=ALL-UNNAMED --add-opens=java.base/sun.security.action=ALL-UNNAMED --add-opens=java.base/sun.util.calendar=ALL-UNNAMED --add-opens=java.security.jgss/sun.security.krb5=ALL-UNNAMED
```

*(On Windows hostnames containing `_`, set `spark.driver.host=127.0.0.1` and `spark.driver.bindAddress=127.0.0.1`.)*
