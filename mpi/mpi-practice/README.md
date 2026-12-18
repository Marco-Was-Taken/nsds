# MPI Practice Workspace (`mpi-practice`)

Workspace dedicato agli esercizi di laboratorio (point-to-point) e alla pratica sui **temi d'esame degli anni passati** di **MPI**, organizzato per anno (come `spark-practice/`).

---

## 📁 Temi d'Esame per Anno

| Anno | Cartella | Tema | File C (starter) | Slide / Traccia |
| :--- | :--- | :--- | :--- | :--- |
| **2024** | [`2024/`](./2024/) | Temperature Simulation (`n = 1000`) | [`temp_simulation_XX.c`](./2024/temp_simulation_XX.c) | [`MPI_eval.pdf`](./2024/MPI_eval.pdf) |
| **2025** | [`2025/`](./2025/) | Local Minima (`N = 256`) | [`local_minima_XX.c`](./2025/local_minima_XX.c) | [`NSDS25_MPI_eval.pdf`](./2025/NSDS25_MPI_eval.pdf) |

> Per aggiungere altri temi d'esame degli anni passati, crea una nuova cartella `<anno>/` (es. `2024/`, `2023/`) con dentro il file `.c`, la traccia `.pdf` e un `Makefile` (copiabile da [`2025/Makefile`](./2025/Makefile)): sia `run-mpi.ps1 -Practice <anno>`, sia `make`, sia `CMakeLists.txt` li rileveranno automaticamente.

---

## 🧪 Esercizi Point-to-Point (Lezione 2)

- [`p2p_01_deadlock.c`](./p2p_01_deadlock.c)
- [`p2p_02_nonblocking_neighbors.c`](./p2p_02_nonblocking_neighbors.c)
- [`p2p_03_ping_pong.c`](./p2p_03_ping_pong.c)
- [`p2p_04_ring_token.c`](./p2p_04_ring_token.c)
- [`p2p_05_probe.c`](./p2p_05_probe.c)

---

## ▶️ Compilare ed Eseguire (PowerShell dalla root del repo)

```powershell
# Tema d'esame 2024 (Temperature Simulation)
.\mpi\run-mpi.ps1 -Practice 2024 -NumProcs 4

# Tema d'esame 2025 (Local Minima)
.\mpi\run-mpi.ps1 -Practice 2025 -NumProcs 4

# Oppure passando direttamente il file .c (anche in VS Code con Ctrl+Alt+N)
.\mpi\run-mpi.ps1 -CFile .\mpi\mpi-practice\2025\local_minima_XX.c -NumProcs 4

# Esercizi P2P
.\mpi\run-mpi.ps1 -Practice p2p_01_deadlock -NumProcs 4 -AppArgs @("send", "10")
```

Oppure da **WSL2**:
```bash
# Compila tutti gli esercizi di pratica e le sottocartelle (es. 2025/)
wsl make -C /mnt/c/Users/marco/Documents/GitHub/nsds/mpi practice

# Oppure dentro una singola cartella d'esame (es. mpi/mpi-practice/2025)
make
make run NP=4
```
