# nsds — Akka, Kafka, Node-RED & Apache Spark

Repository for **Networked Software for Distributed Systems (NSDS)** at **Politecnico di Milano**, organized into four self-contained sections:

- **[`akka/`](./akka/)**: Akka Classic (`akka-actor_2.13`) templates, lab solutions (`lab1-solutions`, `lab2-solutions`), past exams (`past-exam-2022`, `past-exam-2023`), lecture notes, and a ready-to-use **`akka/akka-exam/`** module.
- **[`kafka/`](./kafka/)**: Apache Kafka (`kafka-clients`) templates ([`kafka-lab-template/`](./kafka/kafka-lab-template/README.md)), Lab 1/2 exercises (`lab/`), lecture slides/notes, and a ready-to-use **`kafka/kafka-exam/`** module.
- **[`nodered/`](./nodered/)**: Node-RED (`v5.0.9`) + Mosquitto MQTT setup, lecture flow templates ([`nodered-lab-template/`](./nodered/nodered-lab-template/README.md)), lecture notes, PowerShell/IDE launch scripts, and a ready-to-use **`nodered/nodered-exam/`** workspace.
- **[`spark/`](./spark/)**: Apache Spark (`4.3.0`, Scala `2.13`) installed in WSL2 (`/opt/spark`) with `start-spark.ps1`/`stop-spark.ps1`, lecture slides (`01_overview`, `02_batch`, `03_stream`), comprehensive lecture notes ([`Spark_Lecture_Notes.md`](./spark/notes/Spark_Lecture_Notes.md)), reusable Java templates ([`spark-lab-template/`](./spark/spark-lab-template/README.md)), PowerShell runner (`run-spark.ps1`), and a ready-to-use **`spark/spark-exam/`** module.

---

## 📁 Repository Structure

```text
nsds/
├── pom.xml                       # Root Maven aggregator (akka + kafka + spark)
├── README.md
├── akka/
│   ├── pom.xml                   # Akka parent POM
│   ├── README.md
│   ├── akka-lab-template/        # Reusable Akka actor & pattern templates
│   ├── akka-exam/                # Ready-to-use module for the Akka exam
│   ├── lab1-solutions/           # Lab 1 solutions (Ex 1, 2, 3)
│   ├── lab2-solutions/           # Lab 2 solutions (Ex 4, 5, 6)
│   ├── past-exam-2022/           # 2022 Evaluation Lab + solution
│   ├── past-exam-2023/           # 2023 Evaluation Lab + solution
│   ├── lab/                      # Akka lab PDFs
│   ├── lectures/                 # Akka lecture slides
│   └── notes/                    # Akka lecture notes
├── kafka/
│   ├── pom.xml                   # Kafka parent POM
│   ├── README.md                 # Kafka setup, CLI commands & quick start
│   ├── kafka-lab-template/       # Ready-to-use Kafka templates + README index
│   ├── kafka-exam/               # Ready-to-use module for the Kafka exam
│   ├── lab/                      # Kafka Lab exercises & solutions
│   ├── lectures/                 # Kafka lecture slides
│   └── notes/                    # Kafka lecture notes
├── nodered/
│   ├── README.md                 # Node-RED + Mosquitto setup & IDE guide
│   ├── package.json              # Node-RED & MQTT dependencies + npm scripts
│   ├── start-nodered.ps1         # Start Node-RED (exam / templates) + Mosquitto
│   ├── start-mqtt.ps1            # Start Mosquitto MQTT broker in WSL2 (localhost:1883)
│   ├── nodered-lab-template/     # Reusable flow templates & UDP/MQTT test scripts
│   ├── nodered-exam/             # Ready-to-use workspace for the Node-RED exam
│   ├── lab/                      # Node-RED lab materials
│   ├── lectures/                 # Node-RED lecture slides (1.1–1.3, 2.1–2.2)
│   └── notes/                    # Node-RED lecture notes & exam playbook
└── spark/
    ├── pom.xml                   # Spark parent POM (spark-lab-template + spark-exam)
    ├── README.md                 # Spark 4.3.0 WSL2 + Windows setup & quick start
    ├── start-spark.ps1           # Start Spark Standalone Master (:7077 / UI :8080) & Worker in WSL2
    ├── stop-spark.ps1            # Stop Spark Standalone cluster in WSL2
    ├── run-spark.ps1             # Run any Spark template/exam class with JDK 17/21 + JVM opens
    ├── spark-lab-template/       # 8 Java Spark templates (RDD, SQL/Joins, Dataset, Iterative, DStream, Streaming)
    ├── spark-tutorial/           # Official NSDS Spark tutorial examples (margara/NSDS_spark_tutorial)
    ├── spark-practice/           # Dedicated workspace for practicing past years' Spark exams
    ├── spark-exam/               # Ready-to-use module for the Spark exam
    ├── lab/                      # Spark lab materials (lab1 + Eval 2022, lab2 / Eval 2025)
    ├── lectures/                 # Spark lecture slides (overview, batch/SQL, streaming)
    └── notes/                    # Spark lecture notes & exam cheatsheet
```

---

## 🚀 Quick Build & Run

Compile all Akka, Kafka, and Spark modules from the root directory:

```powershell
mvn clean test-compile
```

Start Spark Standalone Cluster in WSL2 or run an Apache Spark template directly:

```powershell
.\spark\start-spark.ps1
.\spark\run-spark.ps1 -MainClass com.polimi.spark.template.RddBasicsTemplate
.\spark\run-spark.ps1 -MainClass com.polimi.spark.template.SparkSqlDataFrameTemplate
```

Start Node-RED + Mosquitto MQTT broker:

```powershell
.\nodered\start-nodered.ps1 -Mode exam
# or with all lecture templates loaded:
.\nodered\start-nodered.ps1 -Mode templates
```

