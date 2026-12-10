#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/*
 * Exercise 4 (Slide 22) — Dynamic receiving (probe.c)
 *
 * Consegna dalle slide:
 *   - Complete the probe.c example
 *   - Write the code of the receiver:
 *       * Query the availability of a message and get its characteristics
 *       * Receive the message and print it
 *
 * Compilazione ed esecuzione (dalla root del repo):
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-practice\p2p_05_probe.c -NumProcs 4
 */
int main(int argc, char *argv[]) {
    int rank, size;
    const int TAG_DATA = 42;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size < 2) {
        if (rank == 0) {
            fprintf(stderr, "Probe richiede almeno 2 processi (trovati %d).\n", size);
        }
        MPI_Finalize();
        return 1;
    }

    if (rank == 0) {
        /* Ricevente: riceve un messaggio di lunghezza ignota da ciascun altro processo */
        for (int i = 1; i < size; i++) {
            /*
             * TODO:
             * 1. Query the availability of a message and get its characteristics
             * 2. Receive the message and print it
             */
        }
    } else {
        /* Mittenti: ogni worker genera e invia un array di lunghezza casuale */
        srand((unsigned int)(time(NULL) + rank * 1337));
        int count = 1 + (rand() % 8);
        int *data = (int *)malloc((size_t)count * sizeof(int));
        if (data == NULL) {
            fprintf(stderr, "[Rank %d] malloc fallita.\n", rank);
            MPI_Abort(MPI_COMM_WORLD, 1);
        }

        for (int j = 0; j < count; j++) {
            data[j] = rank * 100 + j;
        }

        MPI_Send(data, count, MPI_INT, 0, TAG_DATA, MPI_COMM_WORLD);
        printf("[Rank %d] Inviati %d interi a Rank 0.\n", rank, count);
        free(data);
    }

    MPI_Finalize();
    return 0;
}
