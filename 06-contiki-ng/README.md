# 06 — Contiki-NG (IoT)

Materials, notes, templates, lab exercises, and evaluation labs for the **Contiki-NG / IoT** module of **NSDS (Politecnico di Milano)**.

## Structure

```text
06-contiki-ng/
├── lectures/                     # Official slides (6.0–6.7)
│   ├── 6.0 - Contiki NG Cheat Sheet.pdf
│   ├── 6.1 - Introduction to IoT Software.pdf
│   ├── 6.2 - Contiki NG Protothreads.pdf
│   ├── 6.3 - Contiki NG COOJA.pdf
│   ├── 6.4 - Contiki NG Timers.pdf
│   ├── 6.5 - IoT Networking.pdf
│   ├── 6.6 - Contiki NG RPL.pdf
│   └── 6.7 - Contiki NG MQTT.pdf
├── notes/
│   ├── ContikiNG_Lecture_Notes.md
│   └── ContikiNG_Exam_Review.md
├── templates/                    # 4 C templates (Protothreads, Timers, RPL/UDP, MQTT)
│   └── README.md
├── labs/
│   ├── assignments/              # Contiki NG Lab 1 of 2.pdf & Lab 2 of 2.pdf (canonical copies)
│   ├── lab1/                     # lab1.1.c, lab1.2.c, Makefile
│   ├── ex1-producer-consumer/
│   ├── ex2-timers-sync/
│   ├── ex3-udp-ping-pong/
│   └── ex4-mqtt-random-topic/
└── evaluations/
    ├── eval-2022/                # Simple Sensing Application
    ├── eval-2023/                # Disconnected Sensing (+ PRACTICE_GUIDE.md)
    ├── eval-2024/                # Simple RPL Monitor (canonical assignment.pdf)
    ├── eval-2024-retry/          # Second attempt on Eval 2024 (updated udp-server.c)
    ├── eval-2025/                # Network Data Structure
    └── eval-2026/                # Evaluation Lab 2026 — Group 26 (final submission)
```

## Key Links

- **Lecture Notes**: [`notes/ContikiNG_Lecture_Notes.md`](./notes/ContikiNG_Lecture_Notes.md)
- **Exam Review (2022–2025)**: [`notes/ContikiNG_Exam_Review.md`](./notes/ContikiNG_Exam_Review.md)
- **Templates Index**: [`templates/README.md`](./templates/README.md)
- **Lab Assignments**: [`Contiki NG Lab 1 of 2.pdf`](./labs/assignments/Contiki%20NG%20Lab%201%20of%202.pdf) · [`Contiki NG Lab 2 of 2.pdf`](./labs/assignments/Contiki%20NG%20Lab%202%20of%202.pdf)
- **Evaluations**: [`eval-2022`](./evaluations/eval-2022/README.md) · [`eval-2023`](./evaluations/eval-2023/README.md) · [`eval-2024`](./evaluations/eval-2024/README.md) · [`eval-2024-retry`](./evaluations/eval-2024-retry/README.md) · [`eval-2025`](./evaluations/eval-2025/README.md) · [`eval-2026` (Group 26)](./evaluations/eval-2026/README.md)

## Building / Simulating (Reference)

The private course fork (`bitbucket.org/neslabpolimi/nsds-contiki-ng`) and the 32-bit Ubuntu 16.04 VirtualBox VM are intentionally excluded from this archive. To rebuild or simulate any project:

1. Clone `nsds-contiki-ng` with submodules (`core.autocrlf=false`).
2. Point each `Makefile`'s `CONTIKI` variable to your Contiki-NG checkout.
3. Build with `make TARGET=native` (for protothread/timer apps) or open the `.csc` simulation in **COOJA** (`TARGET=cooja` / `TARGET=sky`).
