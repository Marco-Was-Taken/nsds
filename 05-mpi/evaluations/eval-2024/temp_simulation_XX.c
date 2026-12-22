#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

// Group number:
// Group members:

const double L = 100.0;                 // Length of the 1d domain
const int n = 1000;                     // Total number of points
const int iterations_per_round = 1000;  // Number of iterations for each round of simulation
const double allowed_diff = 0.001;      // Stopping condition: maximum allowed difference between values

double initial_condition(double x, double L) {
    return fabs(x - L / 2);
}

double central_avg(double left_neighbor,double value , double right_neighbor){
    return (left_neighbor + value + right_neighbor) / 3;
}

double edge_avg(double value, double neighbor){
    return (value + neighbor) / 2;
}

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    // TODO
    // Variables declaration and initialization
    int temp_per_proc = n / size;

    double * global_t = NULL;
    double *t = NULL;

    int next = rank == size-1? -1 : (rank+1)%size;
    int prev = rank == 0? -1 : (rank -1 + size) % size;

    if(rank==0){
        global_t = malloc(sizeof(double) * n);
    }

    t = malloc(sizeof(double) * temp_per_proc);

    // TODO
    // Set initial conditions
    if (rank == 0){
        for(int i = 0; i < n; i++){
            double x = i * (L / (n - 1));
            global_t[i] = initial_condition(x, L);
        }
    }

    MPI_Scatter(
        global_t, temp_per_proc, MPI_DOUBLE,
        t, temp_per_proc, MPI_DOUBLE,
        0, MPI_COMM_WORLD
    );

    int round = 0;
    while (1) {
        // Perform one round of iterations
        round++;
        for (int j = 0; j < iterations_per_round; j++) {
            // TODO
            // Implement the code for each iteration
            double enter_prev_neighbor;
            double enter_next_neighbor;
            double exit_next_neighbor = t[temp_per_proc-1];
            double exit_prev_neighbor = t[0];

            if (rank != size - 1) {
                MPI_Send(
                    &exit_next_neighbor, 1, MPI_DOUBLE,
                    next, 0, MPI_COMM_WORLD
                );
            }

            if (rank != 0) {
                MPI_Recv(
                    &enter_prev_neighbor, 1, MPI_DOUBLE,
                    prev, MPI_ANY_TAG, MPI_COMM_WORLD, MPI_STATUS_IGNORE
                );
            }

            if (rank != 0) {
                MPI_Send(
                    &exit_prev_neighbor, 1, MPI_DOUBLE,
                    prev, 0, MPI_COMM_WORLD
                );
            }

            if (rank != size - 1) {
                MPI_Recv(
                    &enter_next_neighbor, 1, MPI_DOUBLE,
                    next, MPI_ANY_TAG, MPI_COMM_WORLD, MPI_STATUS_IGNORE
                );
            }

            double prev_val = t[0];
            t[0] = rank == 0 ? edge_avg(t[0], t[1]) : central_avg(enter_prev_neighbor, t[0], t[1]);

            for (int i = 1; i < temp_per_proc - 1; i++) {
                double curr_val = t[i];
                t[i] = central_avg(prev_val, t[i], t[i + 1]);
                prev_val = curr_val;
            }

            t[temp_per_proc - 1] = rank == size - 1
                ? edge_avg(t[temp_per_proc - 1], prev_val)
                : central_avg(prev_val, t[temp_per_proc - 1], enter_next_neighbor);
        }

        // TODO
        // Compute global minimum and maximum
        double global_min, global_max, max_diff;

        double local_min = t[0];
        double local_max = t[0];

        for(int i = 0; i < temp_per_proc; i++){
            if(t[i] < local_min){
                local_min = t[i];
            }
            if(t[i] > local_max){
                local_max = t[i];
            }
        }

        MPI_Allreduce(
            &local_max, &global_max, 1, MPI_DOUBLE,
            MPI_MAX, MPI_COMM_WORLD
        );

        MPI_Allreduce(
            &local_min, &global_min, 1, MPI_DOUBLE,
            MPI_MIN, MPI_COMM_WORLD
        );

        max_diff = global_max - global_min;

        if (rank == 0) {
            printf("Round: %d\tMin: %f.5\tMax: %f.5\tDiff: %f.5\n", round, global_min, global_max, max_diff);
        }

        // TODO
        // Implement stopping conditions (break)
        if(max_diff < allowed_diff){
            break;
        }
    }

    // TODO 
    // Deallocation
    free(t);
    free(global_t);

    MPI_Finalize();
    return 0;
}
