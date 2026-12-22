# 01 — Akka Classic

Materials, templates, lab solutions, and evaluation labs for the **Actors & Akka** module of **NSDS (Politecnico di Milano)**.

## Structure

```text
01-akka/
├── pom.xml                       # Maven parent POM for all Akka modules
├── lectures/
│   ├── 1 - Actors and Akka.pdf
│   ├── 2 - Actors and Akka.pdf
│   └── 3 - Actors and Akka.pdf
├── notes/
│   ├── Akka_Lecture_Notes.md
│   └── Akka_Lecture_Notes.pdf
├── templates/                    # Reusable Akka Classic actor & pattern templates
│   └── README.md
├── labs/
│   ├── assignments/              # Lab 1 & Lab 2 PDFs
│   ├── lab1/                     # Lab 1 solutions (base, Ex 1A/1B, Ex 2, Ex 3)
│   └── lab2/                     # Lab 2 solutions (Ex 4, Ex 5, Ex 6)
└── evaluations/
    ├── eval-2022/                # Evaluation Lab 2022 (assignment + student + solution)
    ├── eval-2023/                # Evaluation Lab 2023 (assignment + solution)
    └── eval-2026/                # Evaluation Lab 2026 — Group 10 (DistributedCounters)
```

## Key Links

- **Notes**: [`notes/Akka_Lecture_Notes.md`](./notes/Akka_Lecture_Notes.md) ([PDF](./notes/Akka_Lecture_Notes.pdf))
- **Templates**: [`templates/README.md`](./templates/README.md)
- **Evaluations**: [`eval-2022`](./evaluations/eval-2022/README.md) · [`eval-2023`](./evaluations/eval-2023/) · [`eval-2026` (Group 10)](./evaluations/eval-2026/README.md)

## Quick Build & Run

From the repository root:

```bash
mvn -pl 01-akka/templates,01-akka/labs/lab1,01-akka/labs/lab2,01-akka/evaluations/eval-2022,01-akka/evaluations/eval-2023,01-akka/evaluations/eval-2026 compile
```

Run any main class with `exec:java`:

```bash
mvn -f 01-akka/templates/pom.xml exec:java -Dexec.mainClass="com.polimi.akka.template.MainTemplate"
mvn -f 01-akka/labs/lab1/pom.xml exec:java -Dexec.mainClass="com.polimi.nsds.akka.ex3.ContactListApp"
mvn -f 01-akka/labs/lab2/pom.xml exec:java -Dexec.mainClass="com.polimi.nsds.akka.ex6.ProcessingApp"
mvn -f 01-akka/evaluations/eval-2026/pom.xml exec:java -Dexec.mainClass="DistributedCounters"
```
