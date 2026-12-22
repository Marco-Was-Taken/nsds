# NSDS25 — MPI Evaluation Lab (Local Minima)

Cartella di pratica per il tema d'esame MPI **2025** (`NSDS25_MPI_eval`).

- **Traccia / Slide**: [`NSDS25_MPI_eval.pdf`](./NSDS25_MPI_eval.pdf)
- **File starter (con `// TODO`)**: [`local_minima_XX.c`](./local_minima_XX.c)

---

## 📋 Requisiti in breve (da `NSDS25_MPI_eval.pdf`)

- **Obiettivo**: trovare tutti i minimi locali in una matrice intera 2D `A` di dimensione `N x N` (`N = 256`), memorizzata come array lineare **row-major** (`val(A, r, c)` -> `A[r * N + c]`).
- **Processi**: `N` deve essere multiplo del numero di processi (`mpirun -np X` con `X = 2, 4, 8, 16, ...`).
- **Definizione di minimo locale**: un punto i cui 4 vicini adiacenti (sopra, sotto, sinistra, destra) contengono tutti valori strettamente maggiori.
- **Bordi globali**: i bordi della matrice globale (prima/ultima riga e prima/ultima colonna) **non** possono essere minimi locali per definizione.
- **Esecuzione e output**:
  - Il processo `0` alloca e inizializza l'intera matrice `A` tramite `generate_matrix()`.
  - La rilevazione deve avvenire in parallelo minimizzando comunicazione e sincronizzazione.
  - Il processo `0` raccoglie e stampa il numero di minimi locali per ogni riga, in ordine:
    ```text
    Row: 0, local minima: 0
    Row: 1, local minima: x
    Row: 2, local minima: y
    ...
    Row: n-1, local minima: 0
    ```
- **Regole originali di consegna**: rinominare `local_minima_XX.c` sostituendo `XX` con il numero del gruppo e compilare i commenti in testa (`Group number`, `Group members`).

---

## ▶️ Compilare ed Eseguire

Dalla root del repository (PowerShell):

```powershell
# Compila ed esegui con 4 processi (risolve automaticamente il file in 2025/)
make && mpirun --oversubscribe -np 4 ./bin/local_minima_XX

# Oppure passando il path esplicito (utile anche dopo aver rinominato XX)
mpicc -Wall -Wextra -O2 -o local_minima_XX local_minima_XX.c -lm && mpirun --oversubscribe -np 4 ./local_minima_XX

# Solo compilazione
make
```

Da **VS Code**: apri `local_minima_XX.c` e premi `Ctrl+Alt+N` (Code Runner) oppure usa i task `MPI: Compile & Run Current File (...)`.

Da **WSL2** (dentro `05-mpi/evaluations/eval-2025`):

```bash
make
make run NP=4
```
