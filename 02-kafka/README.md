# 02 — Apache Kafka

Materials, cheatsheets, templates, labs, and evaluation labs for the **Apache Kafka** module of **NSDS (Politecnico di Milano)**.

## Structure

```text
02-kafka/
├── pom.xml                       # Maven parent POM for all Kafka modules
├── lectures/
│   ├── kafka_01_motivation.pdf
│   ├── kafka_02_overview.pdf
│   ├── kafka_03_guarantees.pdf
│   └── kafka_lab1.pdf
├── notes/
│   ├── Kafka_Lecture_Notes.md
│   ├── Kafka_Lecture_Notes.pdf
│   ├── Kafka_Delivery_Guarantees_Cheatsheet.md
│   └── Kafka_Delivery_Guarantees_Cheatsheet.pdf
├── templates/                    # 13 reusable Kafka templates (Producer/Consumer/Forwarder/Admin)
│   └── README.md
├── labs/
│   ├── base/                     # Official NSDS Kafka tutorial examples
│   ├── lab1/                     # Lab 1 exercises (Ex 1–4 + transactional)
│   └── lab2/                     # Lab 2 (NSDS26 Kafka Lab 2 / Eval 2025 starter)
└── evaluations/
    ├── eval-2023/                # Evaluation Lab 2023 (AtMostOncePrinter, PopularTopicConsumer)
    ├── eval-2024/                # Evaluation Lab 2024 solutions
    └── eval-2026/                # Evaluation Lab 2026 — Group 11 (Consumers11, Producer, TopicManager)
```

## Notes & Cheatsheets

- **Delivery Guarantees Cheatsheet** (`none` / `at-most-once` / `at-least-once` / `exactly-once`): [`notes/Kafka_Delivery_Guarantees_Cheatsheet.md`](./notes/Kafka_Delivery_Guarantees_Cheatsheet.md) ([PDF](./notes/Kafka_Delivery_Guarantees_Cheatsheet.pdf))
- **Lecture Notes**: [`notes/Kafka_Lecture_Notes.md`](./notes/Kafka_Lecture_Notes.md) ([PDF](./notes/Kafka_Lecture_Notes.pdf))

## Template Index

Full index and decision table in [`templates/README.md`](./templates/README.md):

- [`TopicAdminTemplate`](./templates/src/main/java/com/polimi/kafka/template/TopicAdminTemplate.java)
- [`BasicProducerTemplate`](./templates/src/main/java/com/polimi/kafka/template/BasicProducerTemplate.java) · [`TransactionalProducerTemplate`](./templates/src/main/java/com/polimi/kafka/template/TransactionalProducerTemplate.java)
- [`BasicConsumerTemplate`](./templates/src/main/java/com/polimi/kafka/template/BasicConsumerTemplate.java) · [`AtMostOnceConsumerTemplate`](./templates/src/main/java/com/polimi/kafka/template/AtMostOnceConsumerTemplate.java) · [`ManualCommitConsumerTemplate`](./templates/src/main/java/com/polimi/kafka/template/ManualCommitConsumerTemplate.java) · [`TransactionalConsumerTemplate`](./templates/src/main/java/com/polimi/kafka/template/TransactionalConsumerTemplate.java)
- [`BasicForwarderTemplate`](./templates/src/main/java/com/polimi/kafka/template/BasicForwarderTemplate.java) · [`AtMostOnceForwarderTemplate`](./templates/src/main/java/com/polimi/kafka/template/AtMostOnceForwarderTemplate.java) · [`AtLeastOnceForwarderTemplate`](./templates/src/main/java/com/polimi/kafka/template/AtLeastOnceForwarderTemplate.java) · [`TransactionalForwarderTemplate`](./templates/src/main/java/com/polimi/kafka/template/TransactionalForwarderTemplate.java) · [`WindowedForwarderTemplate`](./templates/src/main/java/com/polimi/kafka/template/WindowedForwarderTemplate.java) · [`StatefulForwarderTemplate`](./templates/src/main/java/com/polimi/kafka/template/StatefulForwarderTemplate.java)

## Running Locally (Reference)

Requires **Java 17+** and a running Kafka broker on `localhost:9092` (e.g. Apache Kafka 3.5.1 with ZooKeeper or KRaft):

```bash
mvn -f 02-kafka/templates/pom.xml compile exec:java -Dexec.mainClass="com.polimi.kafka.template.TopicAdminTemplate" -Dexec.args="inputTopic 2 1 false"
```

Useful Kafka CLI commands:

```bash
kafka-topics.sh --bootstrap-server localhost:9092 --list
kafka-topics.sh --bootstrap-server localhost:9092 --create --topic inputTopic --partitions 2 --replication-factor 1
kafka-console-consumer.sh --bootstrap-server localhost:9092 --topic outputTopic --from-beginning --property print.key=true
kafka-consumer-groups.sh --bootstrap-server localhost:9092 --describe --group groupA
```

> **Note:** In `evaluations/eval-2026/`, the original nested folder structure and broken package names (`NSDS26_kafka_eval.src.main.java...`) were normalized to standard Maven layout under `it.polimi.nsds.kafka.{admin,eval}`.
