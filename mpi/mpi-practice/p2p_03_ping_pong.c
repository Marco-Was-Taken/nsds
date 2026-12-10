#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

/*
 * Exercise 2 (Slide 20) — Ping-Pong
 *
 * Consegna dalle slide:
 *   Write a ping-pong program:
 *   - Process P0 sends a message to process P1 with a number
 *   - Process P1 replies and increments the number
 *   - Stop when the number overcomes a given threshold
 *
 * Compilazione ed esecuzione (dalla root del repo):
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-practice\p2p_03_ping_pong.c -NumProcs 2 -AppArgs @("10")
 */

int main(int argc, char *argv[]) {
    int rank, size;
    const int TAG_PING = 0;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size < 2) {
        if (rank == 0) {
            fprintf(stderr, "Ping-pong richiede almeno 2 processi (trovati %d).\n", size);
        }
        MPI_Finalize();
        return 1;
    }

    int threshold = (argc > 1) ? atoi(argv[1]) : 10;
    if (threshold < 1) {
        threshold = 10;
    }

    if (rank == 0 || rank == 1) {
        int partner = (rank == 0) ? 1 : 0;
        int count = 0;
        MPI_Status status;

        while (count < threshold) {
            if (rank == count % 2) {
                count++;
                MPI_Send(&count, 1, MPI_INT, partner, TAG_PING, MPI_COMM_WORLD);
                printf("[Rank %d] Sent count=%d -> Rank %d\n", rank, count, partner);
            } else {
                MPI_Recv(&count, 1, MPI_INT, partner, TAG_PING, MPI_COMM_WORLD, &status);
                printf("[Rank %d] Received count=%d <- Rank %d (tag=%d)\n",
                       rank, count, status.MPI_SOURCE, status.MPI_TAG);
            }
        }
        printf("[Rank %d] Threshold %d raggiunta. Fine.\n", rank, threshold);
    }

    MPI_Finalize();
    return 0;
}
