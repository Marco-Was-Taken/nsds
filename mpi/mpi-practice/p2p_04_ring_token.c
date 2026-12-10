#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

/*
 * Exercise 3 (Slide 21) — Ring communication
 *
 * Consegna dalle slide:
 *   Write a ring communication program:
 *   - A set of processes exchange a token
 *       * Process P0 sends the token to P1
 *       * Process P1 sends the token to P2
 *       * ...
 *   - The program terminates after a given number of iterations over the ring
 *
 * Compilazione ed esecuzione (dalla root del repo):
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-practice\p2p_04_ring_token.c -NumProcs 4 -AppArgs @("3")
 */
int main(int argc, char *argv[]) {
    int rank, size;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size < 2) {
        if (rank == 0) {
            fprintf(stderr, "Ring richiede almeno 2 processi (trovati %d).\n", size);
        }
        MPI_Finalize();
        return 1;
    }

    int rounds = (argc > 1) ? atoi(argv[1]) : 3;
    if (rounds < 1) {
        rounds = 3;
    }

    (void)rounds;

    /* TODO: Implementa la ring communication per `rounds` iterazioni */

    MPI_Finalize();
    return 0;
}
