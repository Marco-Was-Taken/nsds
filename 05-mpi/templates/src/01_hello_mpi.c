#include <mpi.h>
#include <stdio.h>

/*
 * Template 01 — Hello MPI & Environment Discovery (Lecture 1: MPI_01_overview.pdf)
 *
 * Demonstrates:
 *  - MPI_Init / MPI_Finalize
 *  - MPI_Comm_size / MPI_Comm_rank on MPI_COMM_WORLD
 *  - MPI_Get_processor_name
 *  - MPI_Wtime (wall-clock timing)
 *  - Rank-based branching (SPMD: Single Program, Multiple Data/Processes)
 *
 * Run:
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-lab-template\src\01_hello_mpi.c -NumProcs 4
 */
int main(int argc, char *argv[]) {
    int rank, size;
    char processor_name[MPI_MAX_PROCESSOR_NAME];
    int name_len;

    MPI_Init(&argc, &argv);

    double start_time = MPI_Wtime();

    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Get_processor_name(processor_name, &name_len);

    if (rank == 0) {
        printf("[Rank 0] Coordinator starting MPI job with %d processes on host '%s'.\n",
               size, processor_name);
    } else {
        printf("[Rank %d/%d] Worker running on host '%s'.\n",
               rank, size, processor_name);
    }

    MPI_Barrier(MPI_COMM_WORLD);

    double elapsed = MPI_Wtime() - start_time;
    if (rank == 0) {
        printf("[Rank 0] All %d processes synchronized in %.6f seconds.\n", size, elapsed);
    }

    MPI_Finalize();
    return 0;
}
