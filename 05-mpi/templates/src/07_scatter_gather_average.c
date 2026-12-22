#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

/*
 * Template 07 — Scatter & Gather: Parallel Array Average (Lecture 3: Slides 8–9 & Exercise 5)
 *
 * Demonstrates:
 *  - MPI_Scatter: root distributes send_count elements TO EACH process (NOT total N!)
 *  - Local computation on each process's chunk
 *  - MPI_Gather: root collects recv_count elements FROM EACH process (NOT total!)
 *  - Comparison with MPI_Reduce (often simpler/faster when only the global sum is needed)
 *
 * Usage:
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-lab-template\src\07_scatter_gather_average.c -NumProcs 4 -AppArgs @("25")
 */
int main(int argc, char *argv[]) {
    int rank, size;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int elems_per_proc = (argc > 1) ? atoi(argv[1]) : 25;
    if (elems_per_proc < 1) {
        elems_per_proc = 25;
    }
    int total_elems = elems_per_proc * size;

    double *full_array = NULL;
    if (rank == 0) {
        full_array = (double *)malloc((size_t)total_elems * sizeof(double));
        for (int i = 0; i < total_elems; i++) {
            full_array[i] = (double)(i + 1); /* 1.0, 2.0, ..., total_elems */
        }
    }

    /* Every process allocates its local receive chunk */
    double *local_chunk = (double *)malloc((size_t)elems_per_proc * sizeof(double));

    /* Scatter: elems_per_proc elements sent to EACH rank */
    MPI_Scatter(
        full_array,  elems_per_proc, MPI_DOUBLE,
        local_chunk, elems_per_proc, MPI_DOUBLE,
        0, MPI_COMM_WORLD
    );

    /* Compute local average */
    double local_sum = 0.0;
    for (int i = 0; i < elems_per_proc; i++) {
        local_sum += local_chunk[i];
    }
    double local_avg = local_sum / (double)elems_per_proc;
    printf("[Rank %d] Local average over %d elements = %.2f\n", rank, elems_per_proc, local_avg);

    /* Approach A (Exercise 5): MPI_Gather partial averages onto Rank 0 */
    double *all_avgs = NULL;
    if (rank == 0) {
        all_avgs = (double *)malloc((size_t)size * sizeof(double));
    }

    MPI_Gather(
        &local_avg, 1, MPI_DOUBLE,
        all_avgs,   1, MPI_DOUBLE, /* recv_count = 1 element FROM EACH rank */
        0, MPI_COMM_WORLD
    );

    if (rank == 0) {
        double sum_of_avgs = 0.0;
        for (int i = 0; i < size; i++) {
            sum_of_avgs += all_avgs[i];
        }
        double global_avg_gather = sum_of_avgs / (double)size;
        double expected = (double)(total_elems + 1) / 2.0;
        printf("[Rank 0] Global average via MPI_Gather = %.4f (expected %.4f)\n",
               global_avg_gather, expected);
    }

    /* Approach B (alternative): MPI_Reduce local sums directly */
    double global_sum = 0.0;
    MPI_Reduce(&local_sum, &global_sum, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
    if (rank == 0) {
        printf("[Rank 0] Global average via MPI_Reduce = %.4f\n",
               global_sum / (double)total_elems);
    }

    free(local_chunk);
    free(all_avgs);
    free(full_array);

    MPI_Finalize();
    return 0;
}
