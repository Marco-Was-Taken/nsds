#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/*
 * Template 05 — Dynamic Receiving with MPI_Probe & MPI_Get_count (Lecture 2: Slide 18 & Exercise 4)
 *
 * Demonstrates:
 *  - Receiving messages of unknown length without sending a separate size message first
 *  - MPI_Probe(MPI_ANY_SOURCE, MPI_ANY_TAG, comm, &status)
 *  - MPI_Get_count(&status, MPI_INT, &count)
 *  - Dynamically allocating the exact buffer size, then posting a matching MPI_Recv
 *    using status.MPI_SOURCE and status.MPI_TAG
 *
 * Usage:
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-lab-template\src\05_dynamic_probe.c -NumProcs 4
 */
int main(int argc, char *argv[]) {
    int rank, size;
    const int TAG_DATA = 42;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size < 2) {
        if (rank == 0) {
            fprintf(stderr, "Probe demo requires at least 2 processes.\n");
        }
        MPI_Finalize();
        return 1;
    }

    if (rank == 0) {
        /* Receiver: collect one variable-length message from every worker */
        for (int i = 1; i < size; i++) {
            MPI_Status status;
            int count = 0;

            /* 1. Probe blocks until a matching message arrives in the system buffer */
            MPI_Probe(MPI_ANY_SOURCE, TAG_DATA, MPI_COMM_WORLD, &status);

            /* 2. Query the exact number of MPI_INT elements in the incoming message */
            MPI_Get_count(&status, MPI_INT, &count);

            /* 3. Allocate exact buffer and receive specifically from status.MPI_SOURCE */
            int *buf = (int *)malloc((size_t)count * sizeof(int));
            if (buf == NULL) {
                fprintf(stderr, "malloc failed\n");
                MPI_Abort(MPI_COMM_WORLD, 1);
            }

            MPI_Recv(buf, count, MPI_INT, status.MPI_SOURCE, status.MPI_TAG,
                     MPI_COMM_WORLD, MPI_STATUS_IGNORE);

            printf("[Rank 0] Received %d ints from Rank %d (tag=%d): [",
                   count, status.MPI_SOURCE, status.MPI_TAG);
            for (int j = 0; j < count; j++) {
                printf("%d%s", buf[j], (j + 1 < count) ? ", " : "");
            }
            printf("]\n");

            free(buf);
        }
    } else {
        /* Workers: each generates a random-length array and sends it to Rank 0 */
        srand((unsigned int)(time(NULL) + rank * 1337));
        int count = 1 + (rand() % 8);
        int *data = (int *)malloc((size_t)count * sizeof(int));
        for (int j = 0; j < count; j++) {
            data[j] = rank * 100 + j;
        }

        MPI_Send(data, count, MPI_INT, 0, TAG_DATA, MPI_COMM_WORLD);
        printf("[Rank %d] Sent %d ints to Rank 0.\n", rank, count);
        free(data);
    }

    MPI_Finalize();
    return 0;
}
