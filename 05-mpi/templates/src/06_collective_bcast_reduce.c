#include <mpi.h>
#include <stdio.h>

/*
 * Template 06 — Collective Communication: Barrier, Bcast, Reduce, Allreduce & MAXLOC
 * (Lecture 3: Slides 4–7)
 *
 * Demonstrates:
 *  - MPI_Barrier (global synchronization)
 *  - MPI_Bcast (one-to-all broadcast from root)
 *  - MPI_Reduce (element-wise reduction across count elements with MPI_SUM -> root only)
 *  - MPI_Allreduce (reduction result stored on EVERY process)
 *  - MPI_MAXLOC with MPI_DOUBLE_INT (find global maximum value AND the rank owning it)
 *
 * Usage:
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-lab-template\src\06_collective_bcast_reduce.c -NumProcs 4
 */
int main(int argc, char *argv[]) {
    int rank, size;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    /* 1. MPI_Bcast: Rank 0 broadcasts a configuration parameter to all processes */
    int multiplier = 0;
    if (rank == 0) {
        multiplier = 10;
    }
    MPI_Bcast(&multiplier, 1, MPI_INT, 0, MPI_COMM_WORLD);

    /* 2. MPI_Reduce: element-wise sum of a 2-element array across all ranks (Slide 6) */
    int local_vec[2] = {(rank + 1) * multiplier, (rank + 2) * multiplier};
    int global_sum[2] = {0, 0};

    MPI_Reduce(local_vec, global_sum, 2, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        printf("[MPI_Reduce]    Rank 0 got element-wise sum = [%d, %d]\n",
               global_sum[0], global_sum[1]);
    }

    /* 3. MPI_Allreduce: every process gets the global sum */
    int my_val = rank + 1;
    int all_sum = 0;
    MPI_Allreduce(&my_val, &all_sum, 1, MPI_INT, MPI_SUM, MPI_COMM_WORLD);
    printf("[MPI_Allreduce] Rank %d knows sum(1..%d) = %d\n", rank, size, all_sum);

    MPI_Barrier(MPI_COMM_WORLD);

    /* 4. MPI_MAXLOC: find both the maximum value and the rank that produced it */
    struct {
        double val;
        int rank;
    } local_in, global_out;

    local_in.val = (double)((rank * 37 + 11) % 100) + 0.5;
    local_in.rank = rank;

    MPI_Reduce(&local_in, &global_out, 1, MPI_DOUBLE_INT, MPI_MAXLOC, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        printf("[MPI_MAXLOC]    Max value is %.1f owned by Rank %d\n",
               global_out.val, global_out.rank);
    }

    MPI_Finalize();
    return 0;
}
