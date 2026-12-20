# Contiki-NG Practice Workspace (`contiki-ng-practice`)

Workspace dedicato agli esercizi di laboratorio (`labs/`) e alla simulazione dei **temi d'esame degli anni passati** (`2022–2025`) di **Contiki-NG** (organizzati in cartelle separate, come `spark-practice/` e `mpi-practice/`).

> **Guida al Ripasso d'Esame**: consulta [`../notes/ContikiNG_Exam_Review.md`](../notes/ContikiNG_Exam_Review.md) e [`../notes/ContikiNG_Lecture_Notes.md`](../notes/ContikiNG_Lecture_Notes.md).

---

## 🧪 Esercizi di Laboratorio (`labs/`)

Template base per rifare i 4 esercizi delle slide *Contiki-NG Lab Exercises (1/2)* e *(2/2)*:
- **[`labs/README.md`](./labs/README.md)** — Indice & comandi rapidi
  - [`ex1_producer_consumer/`](./labs/ex1_producer_consumer/producer_consumer.c) — Exercise 1 (`native`)
  - [`ex2_timers_sync/`](./labs/ex2_timers_sync/timers_sync.c) — Exercise 2 (`timers-sky.csc`)
  - [`ex3_udp_ping_pong/`](./labs/ex3_udp_ping_pong/udp-client.c) — Exercise 3 (`rpl-udp-loss-cooja.csc`)
  - [`ex4_mqtt_random_topic/`](./labs/ex4_mqtt_random_topic/mqtt_random.c) — Exercise 4 (`mqtt-border-cooja.csc`)

---

## 📁 Temi d'Esame per Anno

| Anno | Cartella | Tema | File Principali | Traccia / Guida |
| :--- | :--- | :--- | :--- | :--- |
| **2022** | [`2022/`](./2022/) | *A Simple Sensing Application* (media temperature + alert staggerati) | [`udp-server.c`](./2022/udp-server.c), [`udp-client.c`](./2022/udp-client.c), [`rpl-udp-cooja.csc`](./2022/rpl-udp-cooja.csc) | [`assignment.pdf`](./2022/assignment.pdf) · [`PRACTICE_GUIDE.md`](./2022/PRACTICE_GUIDE.md) |
| **2023** | [`2023/`](./2023/) | *Disconnected Sensing* (batch locale `MAX_READINGS` + invio media alla riconnessione) | [`udp-client.c`](./2023/udp-client.c), [`udp-server.c`](./2023/udp-server.c), [`rpl-udp-cooja.csc`](./2023/rpl-udp-cooja.csc) | [`assignment.pdf`](./2023/assignment.pdf) · [`PRACTICE_GUIDE.md`](./2023/PRACTICE_GUIDE.md) |
| **2024** | [`2024/`](./2024/) | *A Simple RPL Monitor* (preferred parent, stampa periodica, timeout 3 min) | [`udp-server.c`](./2024/udp-server.c), [`udp-client.c`](./2024/udp-client.c), [`rpl-udp-cooja.csc`](./2024/rpl-udp-cooja.csc) | [`assignment.pdf`](./2024/assignment.pdf) · [`PRACTICE_GUIDE.md`](./2024/PRACTICE_GUIDE.md) |
| **2025** | [`2025/`](./2025/) | *A Network Data Structure* (`lock` / `write` / `read` + timeout 5s + 2 client) | [`udp-server.c`](./2025/udp-server.c), [`udp-client.c`](./2025/udp-client.c), [`rpl-udp-cooja.csc`](./2025/rpl-udp-cooja.csc) | [`Contiki NG Evaluation 25.pdf`](./2025/Contiki%20NG%20Evaluation%2025.pdf) · [`PRACTICE_GUIDE.md`](./2025/PRACTICE_GUIDE.md) |

*(Nella root di `contiki-ng-practice/` resta disponibile anche lo starter generico [`practice_node.c`](./practice_node.c) per test rapidi su `native`.)*

---

## ▶️ Compilare & Simulare (PowerShell / WSL2 / VM)

### 1. Check compilazione rapido in WSL2 (`TARGET=native`)
Ideale per verificare subito sintassi e warning (`-Werror`) senza avviare la VM:

```powershell
# Esempio per 2024 (sostituisci 2022 / 2023 / 2024 / 2025)
.\contiki-ng\run-contiki.ps1 -Action build -Runner wsl -CFile .\contiki-ng\contiki-ng-practice\2024\udp-server.c -Target native
.\contiki-ng\run-contiki.ps1 -Action clean -Runner wsl -CFile .\contiki-ng\contiki-ng-practice\2024\udp-server.c -Target native
```

Da **VS Code**: apri uno qualsiasi dei `.c` (es. `2024/udp-server.c`) → `Ctrl+Shift+P → Tasks: Run Task` → **`Contiki-NG: Build Current File Only (WSL2 native)`** (o `Clean Current Project`).

### 2. Simulazione completa in COOJA (VM VirtualBox)
Tutti gli esami passati usano rete RPL/UDP e richiedono **COOJA**:

```powershell
# 1. Avvia la VM
.\contiki-ng\run-contiki.ps1 -Action vm-start

# 2. Lancia COOJA nella VM
.\contiki-ng\run-contiki.ps1 -Action cooja
```

Dentro COOJA: *File → Open simulation* → scegli `~/contiki-ng/contiki-ng-practice/<anno>/rpl-udp-cooja.csc` (già configurato con `[CONFIG_DIR]/udp-server.c` e `[CONFIG_DIR]/udp-client.c`).

---

## 📦 Regole di Consegna Evaluation Lab (Checklist)

1. Compila `README.md` della cartella d'esame (`Group number`, `Group members`, descrizione max **200 parole**).
2. Pulisci tutti i file compilati prima di creare `contiking-groupXX.zip` (`make TARGET=native clean`, `make TARGET=cooja clean`, `make TARGET=sky clean`, rimozione di `obj_*/`, `*.native`, `*.cooja`, `*.sky`, `COOJA.log`).
3. Inserisci nella root dello `.zip` (nessuna sottocartella!): `README.md`, tutti i `.c`/`.h`, `Makefile` e il `.csc` di test. *(Nota: quando prepari lo `.zip` reale in `contiki-ng-exam/`, non includere `assignment.pdf` o `PRACTICE_GUIDE.md`.)*
