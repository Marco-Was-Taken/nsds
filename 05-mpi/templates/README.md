# MPI Lab & Exam Templates — Indice Rapido

Questa cartella raccoglie **10 template C pronti all'uso** che coprono tutte le 3 lezioni ufficiali di **MPI** (inclusi gli **Esercizi 1–6** delle slide) più i pattern ricorrenti negli Evaluation Lab (**derived struct datatypes**, **custom `MPI_Op`**, **`MPI_Gatherv`**).

> **Appunti completi**: consulta [`MPI_Lecture_Notes.md`](../notes/MPI_Lecture_Notes.md).

---

## 🧭 Quale Template Usare? (Tabella Decisionale)

| Lezione / Scenario | Template | Concetti / API Chiave |
| :--- | :--- | :--- |
| **Lezione 1 — Ambiente MPI** | [`01_hello_mpi.c`](./src/01_hello_mpi.c) | `MPI_Init`, `MPI_Finalize`, `MPI_Comm_size`, `MPI_Comm_rank`, `MPI_Get_processor_name`, `MPI_Wtime` |
| **Lezione 2 (Ex 2) — Ping-Pong** | [`02_p2p_ping_pong.c`](./src/02_p2p_ping_pong.c) | `MPI_Send`, `MPI_Recv`, `MPI_Status` (`MPI_SOURCE`, `MPI_TAG`), alternanza ruoli |
| **Lezione 2 (Ex 3) — Token Ring** | [`03_p2p_ring_token.c`](./src/03_p2p_ring_token.c) | Topologia ad anello, modulo sicuro `(rank - 1 + size) % size`, rottura simmetria su Rank 0 |
| **Lezione 2 (Ex 1) — Fix Deadlock** | [`04_deadlock_and_fixes.c`](./src/04_deadlock_and_fixes.c) | `MPI_Irecv` + `MPI_Isend` + `MPI_Waitall` (scambio bidirezionale) e `MPI_Sendrecv` su buffer grandi |
| **Lezione 2 (Ex 4) — Ricezione Dinamica** | [`05_dynamic_probe.c`](./src/05_dynamic_probe.c) | `MPI_Probe(MPI_ANY_SOURCE, ...)`, `MPI_Get_count`, `malloc`, `MPI_Recv` su `status.MPI_SOURCE` |
| **Lezione 3 — Collettive Base** | [`06_collective_bcast_reduce.c`](./src/06_collective_bcast_reduce.c) | `MPI_Barrier`, `MPI_Bcast`, `MPI_Reduce`, `MPI_Allreduce`, `MPI_MAXLOC` + `MPI_DOUBLE_INT` |
| **Lezione 3 (Ex 5) — Media Parallela** | [`07_scatter_gather_average.c`](./src/07_scatter_gather_average.c) | `MPI_Scatter` (`send_count` per processo!), media locale, `MPI_Gather` vs `MPI_Reduce` |
| **Lezione 3 (Ex 6) — Filtro & Gatherv** | [`08_filter_gatherv.c`](./src/08_filter_gatherv.c) | `MPI_Bcast`, filtro a lunghezza variabile, `MPI_Gather` dei conteggi, prefix-sum `displs`, `MPI_Gatherv` |
| **Lezione 3 — Gruppi & Communicator** | [`09_communicators_split.c`](./src/09_communicators_split.c) | `MPI_Comm_split` (`color`/`key`), `MPI_Comm_group` + `MPI_Group_incl` + `MPI_Comm_create`, `MPI_Comm_free` |
| **Extra Esami — Struct & Custom Op** | [`10_custom_datatypes_and_ops.c`](./src/10_custom_datatypes_and_ops.c) | `MPI_Type_create_struct` (`offsetof`), `MPI_Type_commit`, `MPI_Op_create`, `MPI_Op_free` |

---

## ▶️ Comandi Rapidi (PowerShell dalla root del repo)

```powershell
make && mpirun --oversubscribe -np 4 ./bin/01_hello_mpi
make && mpirun --oversubscribe -np 4 ./bin/02_p2p_ping_pong # -np 2 -AppArgs @("10")
make && mpirun --oversubscribe -np 4 ./bin/03_p2p_ring_token -AppArgs @("3")
make && mpirun --oversubscribe -np 4 ./bin/04_deadlock_and_fixes
make && mpirun --oversubscribe -np 4 ./bin/05_dynamic_probe
make && mpirun --oversubscribe -np 4 ./bin/06_collective_bcast_reduce
make && mpirun --oversubscribe -np 4 ./bin/07_scatter_gather_average -AppArgs @("25")
make && mpirun --oversubscribe -np 4 ./bin/08_filter_gatherv -AppArgs @("5", "12")
make && mpirun --oversubscribe -np 4 ./bin/09_communicators_split # -np 6
make && mpirun --oversubscribe -np 4 ./bin/10_custom_datatypes_and_ops
```
