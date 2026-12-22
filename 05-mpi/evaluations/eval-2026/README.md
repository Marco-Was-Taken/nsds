# Evaluation Lab 2026 — MPI (Group 37)

- **Group number:** 37
- **Group members:** Marco Cannella, Sanjay Rao Puthli, Francesco Marchi
- **Solution:** [`heat_diffusion_37.c`](./heat_diffusion_37.c)

Build with `make` (OpenMPI `mpicc`) or:

```bash
mpicc -Wall -Wextra -O2 -o heat_diffusion_37 heat_diffusion_37.c -lm
mpirun --oversubscribe -np 4 ./heat_diffusion_37
```
