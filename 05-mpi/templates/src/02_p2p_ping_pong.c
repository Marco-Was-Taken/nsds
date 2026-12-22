#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

/*
 * Template 02 — Point-to-Point Ping-Pong (Lecture 2: Exercise 2)
 *
 * Demonstrates:
 *  - Blocking MPI_Send and MPI_Recv
 *  - Message tags and MPI_Status inspection (MPI_SOURCE, MPI_TAG)
 *  - Alternating sender/receiver roles between Rank 0 and Rank 1
 *
 * Usage:
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-lab-template\src\02_p2p_ping_pong.c -NumProcs 2 -AppArgs @("10")
 */
int main(int argc, char *argv[]) {
    int rank, size;
    const int TAG_PING = 0;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size < 2) {
        if (rank == 0) {
            fprintf(stderr, "Ping-pong requires at least 2 processes (got %d).\n", size);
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
                /* My turn to increment and send */
                count++;
                MPI_Send(&count, 1, MPI_INT, partner, TAG_PING, MPI_COMM_WORLD);
                printf("[Rank %d] Sent count=%d -> Rank %d\n", rank, count, partner);
            } else {
                /* Partner's turn: wait to receive updated count */
                MPI_Recv(&count, 1, MPI_INT, partner, TAG_PING, MPI_COMM_WORLD, &status);
                printf("[Rank %d] Received count=%d <- Rank %d (tag=%d)\n",
                       rank, count, status.MPI_SOURCE, status.MPI_TAG);
            }
        }
        printf("[Rank %d] Reached threshold %d. Done.\n", rank, threshold);
    }

    MPI_Finalize();
    return 0;
}
