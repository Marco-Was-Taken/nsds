#include <mpi.h>
#include <stdio.h>

/*
 * Example (Slide 16–17) — Non-blocking calls and deadlock
 *
 * Consegna dalle slide:
 *   - Realizza lo scambio ad anello bidirezionale usando chiamate non-blocking:
 *     ogni processo scambia il proprio rank sia con il vicino precedente sia con il
 *     vicino successivo, esegue eventuale lavoro locale e poi attende il completamento.
 *
 * Compilazione ed esecuzione (dalla root del repo):
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-practice\p2p_02_nonblocking_neighbors.c -NumProcs 4
 */

int main(int argc, char *argv[]) {
    int numtasks, rank;
    int buf[2] = {-1, -1};
    const int tag1 = 1;
    const int tag2 = 2;

    MPI_Init(&argc, &argv);
    MPI_Comm_size(MPI_COMM_WORLD, &numtasks);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    if (numtasks < 2) {
        if (rank == 0) {
            fprintf(stderr, "Servono almeno 2 processi.\n");
        }
        MPI_Finalize();
        return 1;
    }

    int next = (rank + 1) % numtasks;
    int prev = (rank - 1 + numtasks) % numtasks;

    MPI_Request reqs[4];
    MPI_Status stats[4];

    MPI_Irecv(&buf[0], 1, MPI_INT, prev, tag1, MPI_COMM_WORLD, &reqs[0]);
    MPI_Irecv(&buf[1], 1, MPI_INT, next, tag2, MPI_COMM_WORLD, &reqs[1]);
    MPI_Isend(&rank, 1, MPI_INT, prev, tag2, MPI_COMM_WORLD, &reqs[2]);
    MPI_Isend(&rank, 1, MPI_INT, next, tag1, MPI_COMM_WORLD, &reqs[3]);

    /* Lavoro locale sovrapposto alla comunicazione (senza accedere a buf prima di Waitall) */
    int local_work = rank * rank;

    MPI_Waitall(4, reqs, stats);

    printf("[Rank %d] Ricevuto da prev(%d)=%d, da next(%d)=%d (local_work=%d)\n",
           rank, prev, buf[0], next, buf[1], local_work);

    MPI_Finalize();
    return 0;
}
