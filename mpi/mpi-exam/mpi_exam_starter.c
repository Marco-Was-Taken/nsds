#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

/*
 * NSDS MPI Evaluation Lab — Starter Skeleton
 *
 * Compile & run from PowerShell (repo root):
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-exam\mpi_exam_starter.c -NumProcs 4
 *
 * Or directly inside WSL2:
 *   mpicc -Wall -Wextra -O2 -o mpi_exam_starter mpi_exam_starter.c -lm
 *   mpirun -np 4 ./mpi_exam_starter
 */
int main(int argc, char *argv[]) {
    int rank, size;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    /* Example: Rank 0 initializes & broadcasts a parameter, all ranks compute and reduce */
    int param = 0;
    if (rank == 0) {
        param = (argc > 1) ? atoi(argv[1]) : 10;
        printf("[Exam Starter] Running with %d MPI processes (param=%d)\n", size, param);
    }
    MPI_Bcast(&param, 1, MPI_INT, 0, MPI_COMM_WORLD);

    int local_result = (rank + 1) * param;
    int global_sum = 0;
    MPI_Reduce(&local_result, &global_sum, 1, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        printf("[Exam Starter] Global sum = %d\n", global_sum);
    }

    MPI_Finalize();
    return 0;
}
