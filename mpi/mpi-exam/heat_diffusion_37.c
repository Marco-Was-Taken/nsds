/*
 * Group number: 37 
 * Group members: Marco Cannella, Sanjay Rao Puthli, Francesco Marchi
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>

// Set DEBUG to 1 to obtain a deterministic matrix and check the correctness of your code
#define DEBUG 0

// Size of the matrix (N x N). It must be a multiple of the number of processes
const int N = 256;

// Number of iterations of the simulation
const int num_iterations = 1000;

// The maximum value is reported every report_every iterations
const int report_every = 10;

// Access the value of matrix A (stored in a linear array, row-major format) in row r and column c.
// It works on any array with rows of N elements (also on a portion of the matrix)
#define val(A, r, c) ((A)[(r) * N + (c)])

// ---------------------------------------------------------------------------------------------
// PROVIDED: do not modify
// ---------------------------------------------------------------------------------------------

// Initializes the N x N matrix A: global borders are 0, other values are pseudo-random in [0, 100)
// With DEBUG = 1 all values are 0, except for a single point in the middle of the matrix (1000)
static void generate_matrix(double *A) {
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            if (DEBUG) {
                val(A, r, c) = (r == N / 2 && c == N / 2) ? 1000.0 : 0.0;
            } else if (r == 0 || r == N - 1 || c == 0 || c == N - 1) {
                val(A, r, c) = 0.0;
            } else {
                val(A, r, c) = (double) (rand() % 100);
            }
        }
    }
}

// Prints the maximum value of the matrix at a given iteration and its position
// (index is the position in the linear array: row * N + column)
static void print_max(int iteration, double max, int index) {
    printf("Iteration: %d, max: %.6f, position: (%d, %d)\n", iteration, max, index / N, index % N);
}

// ---------------------------------------------------------------------------------------------

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (N % size != 0) {
        if (rank == 0) {
            fprintf(stderr, "N (%d) must be a multiple of the number of processes (%d)\n", N, size);
        }
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    // TODO: Process 0 allocates and initializes the matrix (use generate_matrix)
    double * global_matrix = NULL;

    if(rank == 0){
        global_matrix = malloc(sizeof(double) * N * N);
        generate_matrix(global_matrix);
    }

    // TODO: Distribute the matrix to the processes
    int row_per_proc = N/size;
    int points_per_procs = row_per_proc * N;

    double *local_matrix = malloc(sizeof(double) * points_per_procs);
    double *temp_matrix =  malloc(sizeof(double) * points_per_procs);

    MPI_Scatter(
        global_matrix, points_per_procs, MPI_DOUBLE,
        local_matrix, points_per_procs, MPI_DOUBLE,
        0, MPI_COMM_WORLD
    );

    free(global_matrix);

    double *upper_next_edge = malloc(sizeof(double) * N);
    double *bottom_prev_edge = malloc(sizeof(double) * N);

    int next = (rank == size - 1) ? MPI_PROC_NULL : rank + 1;
    int prev = (rank == 0) ? MPI_PROC_NULL : rank - 1;

    double * max_per_proc = rank==0? malloc(sizeof(double)* size) : NULL;
    int * posmax_per_proc = rank == 0? malloc(sizeof(int)* size) : NULL;


    for (int it = 1; it <= num_iterations; it++) {
        // TODO: Implement one iteration of the simulation
        double local_max = local_matrix[0];
        int local_index = 0;
        
        MPI_Sendrecv(
            local_matrix + (row_per_proc - 1) * N, N, MPI_DOUBLE, next, 0,
            bottom_prev_edge, N, MPI_DOUBLE, prev, 0,
            MPI_COMM_WORLD, MPI_STATUS_IGNORE
        );

        MPI_Sendrecv(
            local_matrix, N, MPI_DOUBLE, prev, 1,
            upper_next_edge, N, MPI_DOUBLE, next, 1,
            MPI_COMM_WORLD, MPI_STATUS_IGNORE
        );

        for (int i = 0; i < row_per_proc; i++) {
            if ((rank == 0 && i == 0) || (rank == size - 1 && i == row_per_proc - 1)) continue;

            for (int j = 1; j < N - 1; j++) {
                double up = (i == 0) ? bottom_prev_edge[j] : val(local_matrix, i - 1, j);
                double down = (i == row_per_proc - 1) ? upper_next_edge[j] : val(local_matrix, i + 1, j);
                double left = val(local_matrix, i, j - 1);
                double right = val(local_matrix, i, j + 1);

                double avg = (up + down + left + right)/4;
                temp_matrix[i * N + j] = avg;

                if(avg > local_max){
                    local_max = avg;
                    local_index = i * N+ j + rank * row_per_proc * N;
                }
            }
        }

        double * temp_swap = local_matrix;
        local_matrix = temp_matrix;
        temp_matrix = temp_swap;


        MPI_Gather(
            &local_max, 1, MPI_DOUBLE,
            max_per_proc, 1, MPI_DOUBLE,
            0, MPI_COMM_WORLD
        );

         MPI_Gather(
            &local_index, 1, MPI_INT,
            posmax_per_proc, 1, MPI_INT,
            0, MPI_COMM_WORLD
        );


        if (it % report_every == 0) {
            // TODO: Process 0 reports the maximum value and its position (use print_max)
            if (rank ==0 ){
                double global_max = max_per_proc[0];
                int global_posmax = posmax_per_proc[0];

                for(int g = 1; g < size; g++){
                    if(max_per_proc[g] > global_max){
                        global_max= max_per_proc[g];
                        global_posmax = posmax_per_proc[g];
                    }
                }

                print_max(it, global_max, global_posmax);
            }
          
        }
    }

    // TODO: Free the allocated memory
    free(local_matrix);
    free(temp_matrix);
    free(max_per_proc);
    free(posmax_per_proc);
    free(upper_next_edge);
    free(bottom_prev_edge);

    MPI_Finalize();
    return 0;
}