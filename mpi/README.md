# NSDS MPI (Message Passing Interface)

Questa cartella contiene la configurazione dell'ambiente **OpenMPI in WSL2**, lo script di compilazione ed esecuzione da PowerShell (`run-mpi.ps1`), i `Makefile` per WSL2, le slide ufficiali delle 3 lezioni, gli appunti completi, 10 template C pronti all'uso e i workspace dedicati a pratica ed esame per la parte di **MPI** del corso **Networked Software for Distributed Systems (NSDS)** al **Politecnico di Milano**.

---

## 🛠️ Ambiente Pre-Installato (WSL2 Ubuntu + Windows)

Tutto il necessario è già installato e verificato in **WSL2 (Ubuntu 24.04)**:
- **Implementazione MPI**: **OpenMPI `4.1.6`** (`openmpi-bin` + `libopenmpi-dev`)
  - Compilatore C: `mpicc` (wrapper su `gcc 13.3.0`)
  - Launcher: `mpirun` / `mpiexec`
- **Build tools**: `make`, `cmake`, `gcc`
- **Runner Windows → WSL2**: [`run-mpi.ps1`](./run-mpi.ps1) compila con `mpicc -Wall -Wextra -O2 ... -lm` ed esegue con `mpirun --oversubscribe -np <N>` in un solo comando da PowerShell o VS Code!

---

## 📁 Struttura della Cartella

```text
mpi/
├── README.md                                  # Questa guida
├── run-mpi.ps1                                # Compila (mpicc) ed esegue (mpirun) qualsiasi file .c via WSL2
├── Makefile                                   # Build/clean rapido di tutti i moduli da WSL2
├── lectures/                                  # Slide ufficiali delle lezioni (Prof. Alessandro Margara)
│   ├── MPI_01_overview.pdf                    # Lezione 1: Storia, HPC vs Big Data, SPMD, mpicc/mpirun, Rank
│   ├── MPI_02_point_to_point.pdf              # Lezione 2: Send/Recv, Datatype, Blocking/Non-Blocking, Deadlock, Probe
│   └── MPI_03_collective.pdf                  # Lezione 3: Barrier, Bcast, Reduce, Scatter, Gather, Communicator
├── notes/
│   └── MPI_Lecture_Notes.md                   # Appunti completi delle 3 lezioni, API & trappole d'esame
├── lab/
│   ├── README.md                              # Indice dei laboratori ufficiali MPI
│   └── lab1/                                  # NSDS26 MPI Lab 1 (slides + monte_carlo, guess, linear_road)
│       ├── README.md
│       ├── Makefile
│       ├── slides/NSDS26_MPI_lab1.pdf
│       └── src/                               # monte_carlo.c, guess.c, linear_road.c
├── mpi-lab-template/                          # 10 template C riutilizzabili (tutte le 3 lezioni + esercizi 1–6)
│   ├── README.md                              # Tabella decisionale & comandi rapidi
│   ├── Makefile
│   └── src/
│       ├── 01_hello_mpi.c                     # Lezione 1: MPI_Init, Comm_size, Comm_rank, Get_processor_name, Wtime
│       ├── 02_p2p_ping_pong.c                 # Lezione 2 (Ex 2): MPI_Send / MPI_Recv, MPI_Status, ping-pong
│       ├── 03_p2p_ring_token.c                # Lezione 2 (Ex 3): Token ring per K iterazioni, modulo sicuro in C
│       ├── 04_deadlock_and_fixes.c            # Lezione 2 (Ex 1): Fix deadlock con Isend/Irecv/Waitall & Sendrecv
│       ├── 05_dynamic_probe.c                 # Lezione 2 (Ex 4): Ricezione dinamica con MPI_Probe + MPI_Get_count
│       ├── 06_collective_bcast_reduce.c       # Lezione 3: Barrier, Bcast, Reduce, Allreduce, MAXLOC
│       ├── 07_scatter_gather_average.c        # Lezione 3 (Ex 5): MPI_Scatter + media locale + MPI_Gather / MPI_Reduce
│       ├── 08_filter_gatherv.c                # Lezione 3 (Ex 6): MPI_Bcast + filtro locale + MPI_Gather + MPI_Gatherv
│       ├── 09_communicators_split.c           # Lezione 3: MPI_Comm_split & MPI_Comm_group / Group_incl / Comm_create
│       └── 10_custom_datatypes_and_ops.c      # Extra Esami: MPI_Type_create_struct & MPI_Op_create
├── mpi-practice/                              # Workspace dedicato per esercitarsi su laboratori ed esami passati
│   ├── README.md
│   ├── Makefile
│   ├── 2024/                                  # NSDS24 MPI Evaluation Lab (Temperature Simulation)
│   │   ├── README.md
│   │   ├── Makefile
│   │   ├── MPI_eval.pdf
│   │   └── temp_simulation_XX.c
│   └── 2025/                                  # NSDS25 MPI Evaluation Lab (Local Minima)
│       ├── README.md
│       ├── Makefile
│       ├── NSDS25_MPI_eval.pdf
│       └── local_minima_XX.c
└── mpi-exam/                                  # Workspace pulito pronto per l'Evaluation Lab MPI
    ├── README.md
    ├── Makefile
    └── mpi_exam_starter.c
```

---

## ▶️ Compilare ed Eseguire Programmi MPI

### 1. Da PowerShell (consigliato — automatico!)
Dalla root del repository:

```powershell
# Eseguire gli esercizi del Lab 1
.\mpi\run-mpi.ps1 -Lab1 monte_carlo -NumProcs 4
.\mpi\run-mpi.ps1 -Lab1 guess -NumProcs 4
.\mpi\run-mpi.ps1 -Lab1 linear_road -NumProcs 4

# Eseguire un template per nome (di default 4 processi)
.\mpi\run-mpi.ps1 -Template 01_hello_mpi
.\mpi\run-mpi.ps1 -Template 02_p2p_ping_pong -NumProcs 2 -AppArgs @("10")
.\mpi\run-mpi.ps1 -Template 03_p2p_ring_token -NumProcs 4 -AppArgs @("3")
.\mpi\run-mpi.ps1 -Template 04_deadlock_and_fixes -NumProcs 4
.\mpi\run-mpi.ps1 -Template 05_dynamic_probe -NumProcs 4
.\mpi\run-mpi.ps1 -Template 06_collective_bcast_reduce -NumProcs 4
.\mpi\run-mpi.ps1 -Template 07_scatter_gather_average -NumProcs 4 -AppArgs @("25")
.\mpi\run-mpi.ps1 -Template 08_filter_gatherv -NumProcs 4 -AppArgs @("5", "12")
.\mpi\run-mpi.ps1 -Template 09_communicators_split -NumProcs 6
.\mpi\run-mpi.ps1 -Template 10_custom_datatypes_and_ops -NumProcs 4

# Eseguire un tema d'esame di pratica (es. 2025)
.\mpi\run-mpi.ps1 -Practice 2025 -NumProcs 4

# Eseguire qualsiasi file .c (es. modulo d'esame o pratica)
.\mpi\run-mpi.ps1 -CFile .\mpi\mpi-exam\mpi_exam_starter.c -NumProcs 4

# Solo compilazione (verifica errori/warning senza eseguire)
.\mpi\run-mpi.ps1 -CFile .\mpi\mpi-exam\mpi_exam_starter.c -CompileOnly
```

### 2. Direttamente da WSL2 (`make` o `mpicc` / `mpirun`)
```powershell
# Compilare tutti i template e lo starter d'esame in un colpo solo
wsl make -C /mnt/c/Users/marco/Documents/GitHub/nsds/mpi all

# Pulire tutti i binari generati
wsl make -C /mnt/c/Users/marco/Documents/GitHub/nsds/mpi clean
```

Oppure aprendo una shell `wsl` dentro `mpi/mpi-exam`:
```bash
mpicc -Wall -Wextra -O2 -o mpi_exam_starter mpi_exam_starter.c -lm
mpirun --oversubscribe -np 4 ./mpi_exam_starter
```

### 3. Da IntelliJ IDEA (già configurato!)
IntelliJ IDEA include già il syntax highlighting C tramite il bundle TextMate `cpp` e **5 Run Configuration pronte in alto a destra**:
- **`MPI Lab 1 (Monte Carlo)`**, **`MPI Lab 1 (Guess Game)`**, **`MPI Lab 1 (Linear Road)`**
- **`MPI Exam Starter`**
- **`MPI Build All (WSL2)`**

Per compilare ed eseguire **qualsiasi file `.c` aperto** con un clic (`Tools → External Tools`):
1. Vai in **Settings (`Ctrl+Alt+S`) → Tools → External Tools → `+`**.
2. Imposta:
   - **Name**: `MPI: Compile & Run Current File`
   - **Program**: `powershell.exe`
   - **Arguments**: `-ExecutionPolicy Bypass -File "$ProjectFileDir$\mpi\run-mpi.ps1" -CFile "$FilePath$" -NumProcs 4`
   - **Working directory**: `$ProjectFileDir$`
3. *(Opzionale)* Assegna una scorciatoia in **Settings → Keymap → External Tools → MPI: Compile & Run Current File**.

### 4. Da CLion (consigliato per IntelliSense completo su C e `<mpi.h>`)
IntelliJ IDEA non dispone di un plugin ufficiale JetBrains per C/C++ (autocompletamento di `<mpi.h>`, go-to-definition, analisi statica e debugger GDB). Se vuoi supporto C completo, apri la cartella **`mpi/`** in **CLion** (che sfrutta [`CMakeLists.txt`](./CMakeLists.txt)):
1. **Settings → Build, Execution, Deployment → Toolchains → `+` → WSL** (seleziona `Ubuntu`, verifica `gcc`/`make`/`cmake`).
2. **Settings → Build, Execution, Deployment → CMake**: imposta il profilo sul toolchain **WSL**.
3. Tutti i target (`lab1_*`, `tpl_*`, `exam_*`, `practice_*`) vengono rilevati automaticamente con autocompletamento su `<mpi.h>`.

### 5. Da VS Code (già configurato!)
- **Code Runner** (`Ctrl+Alt+N` o tasto Play): esegue automaticamente il file `.c` aperto con `run-mpi.ps1` (4 processi).
- **VS Code Tasks** (`Ctrl+Shift+P` → *Tasks: Run Task*):
  - `MPI: Compile & Run Current File (4 procs)`
  - `MPI: Compile & Run Current File (Custom -np)`
  - `MPI: Build All Templates & Exam (WSL2 make)`

---

## 📚 Appunti & Template Pronti

- **Appunti Completi delle 3 Lezioni & Cheatsheet d'Esame**: [`notes/MPI_Lecture_Notes.md`](./notes/MPI_Lecture_Notes.md)
- **Indice dei Template & Tabella Decisionale**: [`mpi-lab-template/README.md`](./mpi-lab-template/README.md)
- **Workspace di Pratica**: [`mpi-practice/README.md`](./mpi-practice/README.md)
- **Modulo d'Esame**: [`mpi-exam/README.md`](./mpi-exam/README.md)
