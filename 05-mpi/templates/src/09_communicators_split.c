#include <mpi.h>
#include <stdio.h>

/*
 * Template 09 — Custom Communicators & Groups (Lecture 3: Slide 10)
 *
 * Demonstrates:
 *  1. MPI_Comm_split(comm, color, key, &newcomm):
 *     - Partitions MPI_COMM_WORLD into even-rank and odd-rank sub-communicators.
 *     - Collective operations inside sub_comm only involve processes of the same color.
 *     - Passing color = MPI_UNDEFINED excludes a process (receives MPI_COMM_NULL).
 *  2. MPI_Comm_group + MPI_Group_incl + MPI_Comm_create:
 *     - Builds a custom communicator containing only a chosen subset of ranks (e.g. first half).
 *  3. Proper cleanup with MPI_Comm_free and MPI_Group_free.
 *
 * Usage:
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-lab-template\src\09_communicators_split.c -NumProcs 6
 */
int main(int argc, char *argv[]) {
    int world_rank, world_size;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);
    MPI_Comm_size(MPI_COMM_WORLD, &world_size);

    /* =========================================================================
     * PART 1: MPI_Comm_split (even ranks = color 0, odd ranks = color 1)
     * ========================================================================= */
    int color = world_rank % 2;
    int key = world_rank; /* preserves ascending order inside each color */
    MPI_Comm parity_comm;

    MPI_Comm_split(MPI_COMM_WORLD, color, key, &parity_comm);

    int sub_rank, sub_size;
    MPI_Comm_rank(parity_comm, &sub_rank);
    MPI_Comm_size(parity_comm, &sub_size);

    /* Collective sum ONLY within the same parity group */
    int group_sum = 0;
    MPI_Allreduce(&world_rank, &group_sum, 1, MPI_INT, MPI_SUM, parity_comm);

    printf("[Split] World %d/%d -> color=%d (%s), sub_rank=%d/%d, sum_of_world_ranks=%d\n",
           world_rank, world_size, color, (color == 0 ? "EVEN" : "ODD"),
           sub_rank, sub_size, group_sum);

    MPI_Comm_free(&parity_comm);
    MPI_Barrier(MPI_COMM_WORLD);

    /* =========================================================================
     * PART 2: MPI_Comm_group + MPI_Group_incl + MPI_Comm_create
     * Build a communicator containing only the first half of processes.
     * NOTE: MPI_Comm_create is collective on MPI_COMM_WORLD, so ALL ranks call it;
     *       ranks not in the new group receive MPI_COMM_NULL!
     * ========================================================================= */
    MPI_Group world_group, first_half_group;
    MPI_Comm first_half_comm;

    int half = (world_size + 1) / 2;
    int ranks_to_include[64];
    if (half > 64) half = 64;
    for (int i = 0; i < half; i++) {
        ranks_to_include[i] = i;
    }

    MPI_Comm_group(MPI_COMM_WORLD, &world_group);
    MPI_Group_incl(world_group, half, ranks_to_include, &first_half_group);
    MPI_Comm_create(MPI_COMM_WORLD, first_half_group, &first_half_comm);

    if (first_half_comm != MPI_COMM_NULL) {
        int h_rank, h_size;
        MPI_Comm_rank(first_half_comm, &h_rank);
        MPI_Comm_size(first_half_comm, &h_size);

        int bcast_val = (h_rank == 0) ? 999 : 0;
        MPI_Bcast(&bcast_val, 1, MPI_INT, 0, first_half_comm);
        printf("[Group] World %d is IN first_half_comm (rank %d/%d), got bcast=%d\n",
               world_rank, h_rank, h_size, bcast_val);

        MPI_Comm_free(&first_half_comm);
    } else {
        printf("[Group] World %d is NOT in first_half_comm (MPI_COMM_NULL)\n", world_rank);
    }

    MPI_Group_free(&first_half_group);
    MPI_Group_free(&world_group);

    MPI_Finalize();
    return 0;
}
