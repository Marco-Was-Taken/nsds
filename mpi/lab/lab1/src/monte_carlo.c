#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <mpi.h>

const int num_iter_per_proc = 10 * 1000 * 1000;

int main(void) {
  MPI_Init(NULL, NULL);

  int rank;
  int num_procs;
  long local_sum = 0;
  long sum = 0;

  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &num_procs);

  srand((unsigned int) (time(NULL) + rank));

  for (int i = 0; i < num_iter_per_proc; i++) {
    double x = (double) rand() / RAND_MAX;
    double y = (double) rand() / RAND_MAX;
    if (x * x + y * y <= 1.0) {
      local_sum++;
    }
  }

  MPI_Reduce(&local_sum, &sum, 1, MPI_LONG, MPI_SUM, 0, MPI_COMM_WORLD);

  if (rank == 0) {
    double pi = (4.0 * sum) / ((double) num_iter_per_proc * num_procs);
    printf("Pi = %f\n", pi);
  }

  MPI_Finalize();
  return 0;
}
