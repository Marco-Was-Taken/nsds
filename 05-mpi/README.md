# 05 — MPI (Message Passing Interface)

Materials, notes, C templates, labs, practice exercises, and evaluation labs for the **MPI** module of **NSDS (Politecnico di Milano)**.

## Structure

```text
05-mpi/
├── lectures/
│   ├── MPI_01_overview.pdf
│   ├── MPI_02_point_to_point.pdf
│   └── MPI_03_collective.pdf
├── notes/
│   └── MPI_Lecture_Notes.md
├── templates/                    # 10 C MPI templates + Makefile + README
│   ├── README.md
│   ├── Makefile
│   └── src/
├── labs/
│   ├── lab1/                     # NSDS26 MPI Lab 1 (monte_carlo, guess, linear_road)
│   ├── lab2/                     # NSDS26 MPI Lab 2 (ants_simulation_XX.c)
│   └── p2p-exercises/            # Point-to-point practice exercises (p2p_01 .. p2p_05)
└── evaluations/
    ├── eval-2024/                # Temperature Simulation (MPI_eval.pdf)
    ├── eval-2025/                # Local Minima (NSDS25_MPI_eval.pdf)
    └── eval-2026/                # Evaluation Lab 2026 — Group 37 (heat_diffusion_37.c)
```

## Key Links

- **Lecture Notes**: [`notes/MPI_Lecture_Notes.md`](./notes/MPI_Lecture_Notes.md)
- **Templates Index**: [`templates/README.md`](./templates/README.md)
- **Lab 1**: [`labs/lab1/README.md`](./labs/lab1/README.md) · **P2P Exercises**: [`labs/p2p-exercises/README.md`](./labs/p2p-exercises/README.md)
- **Evaluations**: [`eval-2024`](./evaluations/eval-2024/README.md) · [`eval-2025`](./evaluations/eval-2025/README.md) · [`eval-2026` (Group 37)](./evaluations/eval-2026/heat_diffusion_37.c)

## Compile & Run (Reference)

Tested with **OpenMPI 4.1.6** on Ubuntu 24.04 (`openmpi-bin` + `libopenmpi-dev`):

```bash
mpicc -Wall -Wextra -O2 -o heat_diffusion_37 05-mpi/evaluations/eval-2026/heat_diffusion_37.c -lm
mpirun --oversubscribe -np 4 ./heat_diffusion_37
```

Each folder with a `Makefile` (`templates/`, `labs/lab1/`, `labs/p2p-exercises/`, `evaluations/eval-2024..2026/`) can also be built directly with `make`.
