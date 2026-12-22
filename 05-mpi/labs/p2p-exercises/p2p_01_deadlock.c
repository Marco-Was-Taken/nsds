#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Exercise 1 (Slide 14, 15, 19) — Deadlock
 *
 * Consegna dalle slide:
 *   - Deadlock circolare (Slide 14) / altro esempio di deadlock (Slide 15)
 *   - Modify the deadlock (Slide 19):
 *       1. Using normal asynchronous communication
 *          - Does it work?
 *          - Is it safe?
 *       2. Using non-blocking calls
 *       3. Using MPI_Sendrecv
 *
 * Compilazione ed esecuzione (dalla root del repo):
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-practice\p2p_01_deadlock.c -NumProcs 4 -AppArgs @("ssend", "10")
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-practice\p2p_01_deadlock.c -NumProcs 4 -AppArgs @("tags")
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-practice\p2p_01_deadlock.c -NumProcs 4 -AppArgs @("send", "10")
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-practice\p2p_01_deadlock.c -NumProcs 4 -AppArgs @("nonblocking", "100000")
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-practice\p2p_01_deadlock.c -NumProcs 4 -AppArgs @("sendrecv", "100000")
 */
int main(int argc, char *argv[]) {
    int rank, size;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size < 2) {
        if (rank == 0) {
            fprintf(stderr, "Servono almeno 2 processi (trovati %d).\n", size);
        }
        MPI_Finalize();
        return 1;
    }

    const char *mode = (argc > 1) ? argv[1] : "send";
    int n = (argc > 2) ? atoi(argv[2]) : 10;
    if (n <= 0) {
        n = 10;
    }

    int *a = (int *)malloc((size_t)n * sizeof(int));
    int *b = (int *)malloc((size_t)n * sizeof(int));
    if (a == NULL || b == NULL) {
        fprintf(stderr, "[Rank %d] malloc fallita.\n", rank);
        free(a);
        free(b);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    for (int i = 0; i < n; i++) {
        a[i] = rank * 1000 + i;
        b[i] = -1;
    }

    int next = (rank + 1) % size;
    int prev = (rank - 1 + size) % size;

    if (strcmp(mode, "ssend") == 0) {
        printf("[Process %d]: Ssend. \n", rank);

        MPI_Ssend(a, n, MPI_INT, next, 0, MPI_COMM_WORLD);

        MPI_Status status;

        printf("[Process %d]: Recv. \n", rank);

        MPI_Recv(b, n, MPI_INT, prev, MPI_ANY_TAG, MPI_COMM_WORLD, &status);

    } else if (strcmp(mode, "tags") == 0) {
        /* Slide 15: P0 invia tag 1 poi tag 2 con MPI_Ssend; P1 riceve tag 2 poi tag 1 */
        if (rank == 0) {
            printf("[Process 0]: Ssend tag 1 -> 1, poi tag 2 -> 1.\n");
            MPI_Ssend(a, n, MPI_INT, 1, 1, MPI_COMM_WORLD);
            MPI_Ssend(b, n, MPI_INT, 1, 2, MPI_COMM_WORLD);
        } else if (rank == 1) {
            MPI_Status status;
            printf("[Process 1]: Recv tag 2 <- 0, poi tag 1 <- 0.\n");
            MPI_Recv(b, n, MPI_INT, 0, 2, MPI_COMM_WORLD, &status);
            MPI_Recv(a, n, MPI_INT, 0, 1, MPI_COMM_WORLD, &status);
        }

    } else if (strcmp(mode, "send") == 0) {
        /* Slide 19 (1): Comunicazione asincrona standard (MPI_Send + MPI_Recv) */
        MPI_Status status;

        MPI_Send(a, n, MPI_INT, next, 0, MPI_COMM_WORLD);
        MPI_Recv(b, n, MPI_INT, prev, 0, MPI_COMM_WORLD, &status);

    } else if (strcmp(mode, "nonblocking") == 0) {
        /* Slide 19 (2): Chiamate non-blocking (MPI_Irecv + MPI_Isend + MPI_Waitall) */
        MPI_Request reqs[2];
        MPI_Status stats[2];

        MPI_Irecv(b, n, MPI_INT, prev, 0, MPI_COMM_WORLD, &reqs[0]);
        MPI_Isend(a, n, MPI_INT, next, 0, MPI_COMM_WORLD, &reqs[1]);
        MPI_Waitall(2, reqs, stats);

    } else if (strcmp(mode, "sendrecv") == 0) {
        /* Slide 19 (3): MPI_Sendrecv (sempre deadlock-free) */
        MPI_Status status;

        MPI_Sendrecv(
            a, n, MPI_INT, next, 0,
            b, n, MPI_INT, prev, 0,
            MPI_COMM_WORLD, &status
        );
    } else {
        if (rank == 0) {
            fprintf(stderr, "Modalita' non valida '%s'. Usa: ssend | tags | send | nonblocking | sendrecv\n", mode);
        }
    }

    printf("[Rank %d] Fine (%s, n=%d): b[0] = %d\n", rank, mode, n, b[0]);

    free(a);
    free(b);
    MPI_Finalize();
    return 0;
}
