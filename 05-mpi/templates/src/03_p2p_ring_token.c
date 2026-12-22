#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

/*
 * Template 03 — Ring Token Passing (Lecture 2: Exercise 3)
 *
 * Demonstrates:
 *  - Circular topology: P0 -> P1 -> ... -> P(size-1) -> P0
 *  - Safe modulo arithmetic in C: prev = (rank - 1 + size) % size
 *    (IMPORTANT: in C, (0 - 1) % size evaluates to -1, NOT size - 1!)
 *  - Breaking symmetry at Rank 0 so the ring never deadlocks
 *
 * Usage:
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-lab-template\src\03_p2p_ring_token.c -NumProcs 4 -AppArgs @("3")
 */
int main(int argc, char *argv[]) {
    int rank, size;
    const int TAG_TOKEN = 1;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size < 2) {
        if (rank == 0) {
            fprintf(stderr, "Ring requires at least 2 processes (got %d).\n", size);
        }
        MPI_Finalize();
        return 1;
    }

    int rounds = (argc > 1) ? atoi(argv[1]) : 3;
    int next = (rank + 1) % size;
    int prev = (rank - 1 + size) % size;
    int token = 0;

    for (int r = 0; r < rounds; r++) {
        if (rank == 0) {
            if (r == 0) {
                token = 1; /* Initial token injected by Rank 0 */
            }
            printf("[Round %d] Rank 0 sending token=%d -> Rank %d\n", r + 1, token, next);
            MPI_Send(&token, 1, MPI_INT, next, TAG_TOKEN, MPI_COMM_WORLD);

            MPI_Recv(&token, 1, MPI_INT, prev, TAG_TOKEN, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            printf("[Round %d] Rank 0 received token=%d <- Rank %d (round complete)\n",
                   r + 1, token, prev);
            token++;
        } else {
            MPI_Recv(&token, 1, MPI_INT, prev, TAG_TOKEN, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            token++;
            printf("[Round %d] Rank %d forwarding token=%d -> Rank %d\n", r + 1, rank, token, next);
            MPI_Send(&token, 1, MPI_INT, next, TAG_TOKEN, MPI_COMM_WORLD);
        }
    }

    MPI_Finalize();
    return 0;
}
