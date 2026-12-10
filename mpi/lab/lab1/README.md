# NSDS26 — MPI Lab 1

Materiale ufficiale del primo laboratorio di **MPI** (Prof. Alessandro Margara, Politecnico di Milano).

- **Slide / Tracce**: [`slides/NSDS26_MPI_lab1.pdf`](./slides/NSDS26_MPI_lab1.pdf)
- **File starter (con `// TODO`)**:
  1. **Exercise 1 — Monte Carlo $\pi$**: [`src/monte_carlo.c`](./src/monte_carlo.c)
     - Ogni processo genera `num_iter_per_proc` punti casuali $(x, y) \in [0, 1]^2$, conta quanti cadono nel quarto di cerchio ($x^2 + y^2 \le 1$) e riduce su `rank == 0` (`MPI_Reduce` con `MPI_SUM`) per stimare $\pi = 4A$.
  2. **Exercise 2 — Guess Game**: [`src/guess.c`](./src/guess.c)
     - `num_rounds` round; il `leader` (inizialmente `0`) sceglie un numero $X \in [1, 1000]$. Tutti i processi (incluso il leader) scelgono un numero e lo inviano al leader (`MPI_Gather` verso `root = leader`); chi è più vicino a $X$ vince e diventa leader del round successivo (in caso di parità nessuno vince e il leader non cambia). Il leader diffonde il vincitore (`MPI_Bcast`) e `rank == 0` aggiorna e stampa la classifica.
  3. **Exercise 3 — Linear Road Traffic Simulator**: [`src/linear_road.c`](./src/linear_road.c)
     - Strada lineare divisa in `num_segments` (`256`, multiplo di `num_procs`) segmenti su `num_iterations` (`1000`) round. A ogni iterazione entrano nuove auto nel segmento `0` (`create_random_input()`), ogni auto resta o avanza al segmento successivo (`move_next_segment()`), le auto che escono dall'ultimo segmento lasciano la simulazione. Ogni `count_every` (`10`) iterazioni `rank == 0` stampa la somma globale delle auto in strada.
     - Imposta `#define DEBUG 1` per verificare la correttezza in modo deterministico (1 auto nuova per round, tutte avanzano sempre di 1 segmento).

---

## ▶️ Compilare ed Eseguire (PowerShell dalla root del repo)

```powershell
# Exercise 1 — Monte Carlo Pi
.\mpi\run-mpi.ps1 -Lab1 monte_carlo -NumProcs 4

# Exercise 2 — Guess Game
.\mpi\run-mpi.ps1 -Lab1 guess -NumProcs 4

# Exercise 3 — Linear Road Traffic Simulator (num_segments = 256 -> usa 2, 4, 8, 16 processi)
.\mpi\run-mpi.ps1 -Lab1 linear_road -NumProcs 4
```

Oppure passando il path esplicito (o premendo **Play / `Ctrl+Alt+N`** con Code Runner in VS Code sul file aperto):

```powershell
.\mpi\run-mpi.ps1 -CFile .\mpi\lab\lab1\src\monte_carlo.c -NumProcs 4
.\mpi\run-mpi.ps1 -CFile .\mpi\lab\lab1\src\guess.c -NumProcs 4
.\mpi\run-mpi.ps1 -CFile .\mpi\lab\lab1\src\linear_road.c -NumProcs 4
```

Oppure da WSL2:
```bash
wsl make -C /mnt/c/Users/marco/Documents/GitHub/nsds/mpi/lab/lab1 all
```
