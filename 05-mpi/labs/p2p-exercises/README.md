# MPI Point-to-Point Practice Exercises

Small standalone C exercises covering core MPI point-to-point patterns:

- `p2p_01_deadlock.c` — Deadlock illustration and fixes
- `p2p_02_nonblocking_neighbors.c` — Non-blocking neighbor exchange (`MPI_Isend` / `MPI_Irecv`)
- `p2p_03_ping_pong.c` — Ping-pong message passing
- `p2p_04_ring_token.c` — Ring token passing
- `p2p_05_probe.c` — Dynamic message length via `MPI_Probe`

Build all exercises with `make` (requires `mpicc` / OpenMPI).

Past evaluation labs are located in [`../../evaluations/`](../../evaluations/):
- [`eval-2024/`](../../evaluations/eval-2024/README.md) — Temperature Simulation ([`MPI_eval.pdf`](../../evaluations/eval-2024/MPI_eval.pdf))
- [`eval-2025/`](../../evaluations/eval-2025/README.md) — Local Minima ([`NSDS25_MPI_eval.pdf`](../../evaluations/eval-2025/NSDS25_MPI_eval.pdf))
- [`eval-2026/`](../../evaluations/eval-2026/README.md) — Heat Diffusion, Group 37
