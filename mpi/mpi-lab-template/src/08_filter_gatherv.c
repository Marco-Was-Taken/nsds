#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/*
 * Template 08 — Variable-Length Gather: Parallel Filtering with MPI_Bcast + MPI_Gatherv
 * (Lecture 3: Exercise 6)
 *
 * Problem:
 *  - Rank 0 broadcasts a divisor N.
 *  - Each process generates a local random array and retains only multiples of N.
 *  - Because each rank produces a DIFFERENT number of matches, standard MPI_Gather
 *    cannot be used directly -> use the classic 2-step pattern:
 *      Step 1: MPI_Gather the local counts to Rank 0.
 *      Step 2: Rank 0 computes prefix-sum displacements (displs) and total_count,
 *              allocates the result buffer, and invokes MPI_Gatherv!
 *
 * Usage:
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-lab-template\src\08_filter_gatherv.c -NumProcs 4 -AppArgs @("5", "12")
 */
int main(int argc, char *argv[]) {
    int rank, size;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int divisor = 0;
    int local_len = 12;

    if (rank == 0) {
        divisor = (argc > 1) ? atoi(argv[1]) : 5;
        if (divisor <= 0) divisor = 5;
        if (argc > 2 && atoi(argv[2]) > 0) local_len = atoi(argv[2]);
    }

    /* Broadcast N (divisor) and local_len from Rank 0 to all ranks */
    MPI_Bcast(&divisor, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&local_len, 1, MPI_INT, 0, MPI_COMM_WORLD);

    /* Each process generates random numbers and filters multiples of divisor */
    srand((unsigned int)(time(NULL) + rank * 7919));
    int *filtered = (int *)malloc((size_t)local_len * sizeof(int));
    int local_count = 0;

    for (int i = 0; i < local_len; i++) {
        int val = 1 + (rand() % 50);
        if (val % divisor == 0) {
            filtered[local_count++] = val;
        }
    }
    printf("[Rank %d] Found %d multiples of %d out of %d random values.\n",
           rank, local_count, divisor, local_len);

    /* Step 1: Gather how many items each process found */
    int *recv_counts = NULL;
    int *displs = NULL;
    int *all_results = NULL;
    int total_found = 0;

    if (rank == 0) {
        recv_counts = (int *)malloc((size_t)size * sizeof(int));
    }

    MPI_Gather(&local_count, 1, MPI_INT, recv_counts, 1, MPI_INT, 0, MPI_COMM_WORLD);

    /* Step 2: Rank 0 computes displacements (exclusive prefix sum) and allocates output */
    if (rank == 0) {
        displs = (int *)malloc((size_t)size * sizeof(int));
        for (int i = 0; i < size; i++) {
            displs[i] = total_found;
            total_found += recv_counts[i];
        }
        all_results = (int *)malloc((size_t)(total_found > 0 ? total_found : 1) * sizeof(int));
    }

    /* Step 3: Variable-length gather into Rank 0's contiguous array */
    MPI_Gatherv(
        filtered, local_count, MPI_INT,
        all_results, recv_counts, displs, MPI_INT,
        0, MPI_COMM_WORLD
    );

    if (rank == 0) {
        printf("[Rank 0] Collected %d total multiples of %d: [", total_found, divisor);
        for (int i = 0; i < total_found; i++) {
            printf("%d%s", all_results[i], (i + 1 < total_found) ? ", " : "");
        }
        printf("]\n");
    }

    free(filtered);
    free(recv_counts);
    free(displs);
    free(all_results);

    MPI_Finalize();
    return 0;
}
