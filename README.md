# NSDS — Networked Software for Distributed Systems

Complete, self-contained course archive for **Networked Software for Distributed Systems (NSDS)** at **Politecnico di Milano** (A.Y. 2025/2026), organized into six uniform modules following the syllabus order.

Every module uses the same layout:

- `lectures/` — Official course slide decks (PDF)
- `notes/` — Comprehensive lecture notes, cheatsheets, and exam reviews (Markdown + PDF where available)
- `templates/` — Reusable reference templates for each technology
- `labs/` — Lab assignments, tutorial code, and solutions
- `evaluations/` — Past evaluation labs (2022–2025) and 2026 group submissions

---

## Course Modules

| # | Module | Stack | Highlights |
| :-: | :--- | :--- | :--- |
| **01** | [`01-akka/`](./01-akka/) | Java 17, Akka Classic (`akka-actor_2.13`) | Lectures 1–3, notes (MD/PDF), templates, Labs 1–2, Eval 2022/2023 & **Eval 2026 (Group 10)** |
| **02** | [`02-kafka/`](./02-kafka/) | Java 17, Apache Kafka (`kafka-clients 3.5.1`) | Lectures 1–3, delivery-guarantees cheatsheet (MD/PDF), 13 templates, Labs 1–2, Eval 2023/2024 & **Eval 2026 (Group 11)** |
| **03** | [`03-nodered/`](./03-nodered/) | Node-RED, UDP, MQTT (Mosquitto) | Lectures 1.1–2.2, notes & JS regex cheatsheet (MD/PDF), 5 flow templates + test scripts, Labs 1–2, Practice 2024–2025 & **Eval 2026** |
| **04** | [`04-spark/`](./04-spark/) | Java 17, Apache Spark (`4.3.0`, Scala `2.13`) | Lectures 1–3, lecture & lab/practice notes, 8 templates, official tutorial, Labs 1–2 & Eval 2022–2025 |
| **05** | [`05-mpi/`](./05-mpi/) | C, OpenMPI (`4.1.6`) | Lectures 1–3, lecture notes, 10 C templates, Labs 1–2, P2P exercises, Eval 2024/2025 & **Eval 2026 (Group 37)** |
| **06** | [`06-contiki-ng/`](./06-contiki-ng/) | C, Contiki-NG, RPL/UDP, MQTT, COOJA | Lectures 6.0–6.7, notes & exam review, 4 templates, Labs 1–2 (Ex 1–4), Eval 2022–2025 & **Eval 2026 (Group 26)** |

---

## Repository Structure

```text
nsds/
├── pom.xml                       # Root Maven aggregator (01-akka + 02-kafka + 04-spark)
├── README.md
├── 01-akka/
│   ├── pom.xml
│   ├── lectures/
│   ├── notes/
│   ├── templates/
│   ├── labs/                     # assignments/, lab1/, lab2/
│   └── evaluations/              # eval-2022/, eval-2023/, eval-2026/
├── 02-kafka/
│   ├── pom.xml
│   ├── lectures/
│   ├── notes/
│   ├── templates/
│   ├── labs/                     # base/, lab1/, lab2/
│   └── evaluations/              # eval-2023/, eval-2024/, eval-2026/
├── 03-nodered/
│   ├── lectures/
│   ├── notes/
│   ├── templates/                # flows/ + scripts/ + settings.js
│   ├── labs/                     # lab1/, lab2/
│   └── evaluations/              # practice-2024-2025/, eval-2026/
├── 04-spark/
│   ├── pom.xml
│   ├── lectures/
│   ├── notes/
│   ├── templates/
│   ├── labs/                     # tutorial/, lab1/, lab2/
│   └── evaluations/              # pom.xml + eval-2022/ .. eval-2025/
├── 05-mpi/
│   ├── lectures/
│   ├── notes/
│   ├── templates/
│   ├── labs/                     # lab1/, lab2/, p2p-exercises/
│   └── evaluations/              # eval-2024/, eval-2025/, eval-2026/
└── 06-contiki-ng/
    ├── lectures/
    ├── notes/
    ├── templates/
    ├── labs/                     # assignments/, lab1/, ex1-producer-consumer/ .. ex4-mqtt-random-topic/
    └── evaluations/              # eval-2022/, eval-2023/, eval-2024/, eval-2024-retry/, eval-2025/, eval-2026/
```

---

## Building / Reading the Archive

- **Java modules (Akka, Kafka, Spark)** — compile all Maven modules from the repository root with JDK 17+:
  ```bash
  mvn test-compile
  ```
  *(Spark 4.3.0 runs best on JDK 17 or 21 with the `--add-opens` JVM flags documented in [`04-spark/README.md`](./04-spark/README.md).)*
- **Node-RED flows** — import any `flows.json` directly into Node-RED (`Ctrl + I`). See [`03-nodered/README.md`](./03-nodered/README.md) for the palette dependencies (`node-red-contrib-chatbot`, `node-red-node-openweathermap`).
- **MPI programs** — compile with `mpicc -Wall -Wextra -O2` and run with `mpirun -np <N>`. See [`05-mpi/README.md`](./05-mpi/README.md).
- **Contiki-NG apps** — build against the course Contiki-NG tree (`nsds-contiki-ng`, intentionally excluded from this archive) using `TARGET=native` or COOJA (`TARGET=cooja` / `TARGET=sky`). See [`06-contiki-ng/README.md`](./06-contiki-ng/README.md).

> **Note:** Local environment artifacts (IDE configs, runner scripts, `node_modules`, compiled binaries, Node-RED runtime databases/credentials, and the `nsds-contiki-ng` fork) were stripped when archiving this repository so it stays clean, portable, and readable.
