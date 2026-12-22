#include <mpi.h>
#include <stdio.h>
#include <string.h>

/*
 * Template 04 — Avoiding Deadlocks: Non-Blocking (Isend/Irecv/Waitall) & MPI_Sendrecv
 * (Lecture 2: Slides 13–17 & Exercise 1)
 *
 * Why naive Send-then-Recv deadlocks:
 *  - With MPI_Ssend (synchronous): guaranteed deadlock when every rank sends before receiving.
 *  - With MPI_Send (standard): UNSAFE! Works only if message fits inside eager system buffer;
 *    deadlocks on large messages or different MPI implementations.
 *
 * Safe patterns demonstrated here:
 *  1. Non-blocking bidirectional ring exchange: MPI_Irecv + MPI_Isend + MPI_Waitall
 *     (allows overlapping computation with communication before MPI_Waitall).
 *  2. Combined blocking MPI_Sendrecv (always deadlock-free for pairwise/ring shifts).
 *
 * Usage:
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-lab-template\src\04_deadlock_and_fixes.c -NumProcs 4
 */
int main(int argc, char *argv[]) {
    int rank, size;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int prev = (rank - 1 + size) % size;
    int next = (rank + 1) % size;

    /* =========================================================================
     * PATTERN 1: Non-blocking bidirectional neighbor exchange (Slide 17)
     * Each process exchanges its rank with BOTH prev and next simultaneously.
     * ========================================================================= */
    {
        int recv_buf[2] = {-1, -1}; /* [0] from prev, [1] from next */
        const int TAG_FWD = 1;      /* rank -> next */
        const int TAG_BWD = 2;      /* rank -> prev */
        MPI_Request reqs[4];
        MPI_Status stats[4];

        MPI_Irecv(&recv_buf[0], 1, MPI_INT, prev, TAG_FWD, MPI_COMM_WORLD, &reqs[0]);
        MPI_Irecv(&recv_buf[1], 1, MPI_INT, next, TAG_BWD, MPI_COMM_WORLD, &reqs[1]);
        MPI_Isend(&rank,        1, MPI_INT, prev, TAG_BWD, MPI_COMM_WORLD, &reqs[2]);
        MPI_Isend(&rank,        1, MPI_INT, next, TAG_FWD, MPI_COMM_WORLD, &reqs[3]);

        /* Overlap local computation here (DO NOT modify send buffer or read recv_buf yet!) */
        int local_work = rank * rank;

        /* Wait until all 4 non-blocking requests have completed */
        MPI_Waitall(4, reqs, stats);

        printf("[Non-Blocking] Rank %d: from prev=%d, from next=%d (local_work=%d)\n",
               rank, recv_buf[0], recv_buf[1], local_work);
    }

    MPI_Barrier(MPI_COMM_WORLD);

    /* =========================================================================
     * PATTERN 2: MPI_Sendrecv (Exercise 1)
     * Atomically sends to next and receives from prev without risk of deadlock,
     * even for very large buffers!
     * ========================================================================= */
    {
        const int N = 100000; /* Large enough to exceed eager threshold if using naive MPI_Send */
        int send_arr[100000];
        int recv_arr[100000];
        for (int i = 0; i < N; i++) {
            send_arr[i] = rank * 1000 + (i % 10);
        }

        MPI_Status status;
        MPI_Sendrecv(
            send_arr, N, MPI_INT, next, 10,
            recv_arr, N, MPI_INT, prev, 10,
            MPI_COMM_WORLD, &status
        );

        printf("[Sendrecv]     Rank %d: received %d ints from Rank %d (recv_arr[0]=%d)\n",
               rank, N, status.MPI_SOURCE, recv_arr[0]);
    }

    MPI_Finalize();
    return 0;
}
