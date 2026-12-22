# NSDS24 — MPI Evaluation Lab (Temperature Simulation)

Cartella di pratica per il tema d'esame MPI **2024** (`NSDS_MPI_eval`, Dicembre 2024).

- **Traccia / Slide**: [`MPI_eval.pdf`](./MPI_eval.pdf)
- **File starter (con `// TODO`)**: [`temp_simulation_XX.c`](./temp_simulation_XX.c)

---

## 📋 Requisiti in breve (da `MPI_eval.pdf`)

- **Dominio**: dominio 1D di lunghezza `L = 100.0` discretizzato in `n = 1000` punti da `x = 0` (`t[0]`) a `x = L` (`t[n-1]`).
- **Processi**: si può assumere che `n` sia multiplo del numero di processi.
- **Inizializzazione**: prima del primo round, inizializzare ogni punto con `initial_condition(x, L)`.
- **Dinamica per round e iterazioni**:
  - Ogni round esegue `iterations_per_round` (`1000`) iterazioni.
  - Punti interni (`0 < p < n - 1`): $t[p]^{i+1} = (t[p-1]^i + t[p]^i + t[p+1]^i) / 3$.
  - Condizioni al bordo: media tra il punto e il suo unico vicino (`(t[0] + t[1]) / 2` a sinistra, `(t[n-2] + t[n-1]) / 2` a destra — *nota: nella slide 6 compare un refuso tipografico su `t[n-1]`, ma il testo specifica la media tra il punto e il suo unico vicino*).
- **Riduzione, stampa e stop**:
  - Al termine di ogni round calcolare il minimo e massimo globale su tutti i punti e la differenza `max - min` (stampa su `rank == 0` già presente nello starter).
  - Fermare la simulazione (`break`) quando `max_diff < allowed_diff` (`0.001`), minimizzando comunicazione e sincronizzazione.
- **Regole originali di consegna**: rinominare `temp_simulation_XX.c` sostituendo `XX` con il numero del gruppo e compilare i commenti in testa (`Group number`, `Group members`).

---

## ▶️ Compilare ed Eseguire

Dalla root del repository (PowerShell):

```powershell
# Compila ed esegui con 4 processi (dopo aver completato i TODO)
make && mpirun --oversubscribe -np 4 ./bin/temp_simulation_XX

# Solo compilazione
make

# Oppure passando il path esplicito
mpicc -Wall -Wextra -O2 -o temp_simulation_XX temp_simulation_XX.c -lm && mpirun --oversubscribe -np 4 ./temp_simulation_XX
```

Da **VS Code**: apri `temp_simulation_XX.c` e premi `Ctrl+Alt+N` (Code Runner) oppure usa i task `MPI: Compile & Run Current File (...)`.

Da **WSL2** (dentro `05-mpi/evaluations/eval-2024`):

```bash
make
make run NP=4
```
