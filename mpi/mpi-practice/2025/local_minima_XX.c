#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

// Group number:
// Group members:

const int N = 256;

// Allocates and initializes matrix
int* generate_matrix() {
  int* A = (int*) malloc(N * N * sizeof(int));
  for (int i = 0; i < N * N; i++) {
    A[i] = rand() % 100;
  }
  return A;
}

const int dr[4] = {-1, 1,  0, 0};
const int dc[4] = { 0, 0, -1, 1};

// Returns the value at the given row and column
int val(int *A, int r, int c) {
  return A[r * N + c];
}

int main(int argc, char** argv) {
  MPI_Init(&argc, &argv);

  int rank, size;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  if (N % size != 0) {
    if (rank == 0) printf("N must be a multiple of the number of processes.\n");
    MPI_Finalize();
    return 0;
  }

  // ------------------------------------------------------------
  // Generate matrix on rank 0
  // ------------------------------------------------------------

  int* fullA = NULL;
  if(rank == 0){
    fullA = generate_matrix();
  }

  // ------------------------------------------------------------
  // Distribute to all processes
  // ------------------------------------------------------------
  int row_per_proc = N / size;
  int points_per_proc = N * row_per_proc;

  int* local = malloc(sizeof(int) * points_per_proc);

  MPI_Scatter(
    fullA, points_per_proc, MPI_INT,
    local, points_per_proc, MPI_INT,
    0, MPI_COMM_WORLD
  );
  

  // ------------------------------------------------------------
  // Free global matrix
  // ------------------------------------------------------------

   free(fullA);
  
  // ------------------------------------------------------------
  // Exchange futher information if needed
  // ------------------------------------------------------------

  int *upper_next_edge = malloc(sizeof(int) * N);
  int *bottom_prev_edge = malloc(sizeof(int) * N);

  int next = (rank == size - 1) ? MPI_PROC_NULL : rank + 1;
  int prev = (rank == 0) ? MPI_PROC_NULL : rank - 1;

  // Send my bottom row down to next; receive prev's bottom row (above my row 0)
  MPI_Sendrecv(
    local + (row_per_proc - 1) * N, N, MPI_INT, next, 0,
    bottom_prev_edge, N, MPI_INT, prev, 0,
    MPI_COMM_WORLD, MPI_STATUS_IGNORE
  );

  // Send my top row up to prev; receive next's top row (below my last row)
  MPI_Sendrecv(
    local, N, MPI_INT, prev, 1,
    upper_next_edge, N, MPI_INT, next, 1,
    MPI_COMM_WORLD, MPI_STATUS_IGNORE
  );

  // ------------------------------------------------------------
  // Compute local minima (excluding GLOBAL borders)
  // ------------------------------------------------------------
  int *local_minima_counter = calloc(row_per_proc, sizeof(int));

  for (int i = 0; i < row_per_proc; i++) {
    if ((rank == 0 && i == 0) || (rank == size - 1 && i == row_per_proc - 1)) continue;

    for (int j = 1; j < N - 1; j++) {
      int cur = val(local, i, j);
      int up = (i == 0) ? bottom_prev_edge[j] : val(local, i - 1, j);
      int down = (i == row_per_proc - 1) ? upper_next_edge[j] : val(local, i + 1, j);
      int left = val(local, i, j - 1);
      int right = val(local, i, j + 1);

      if (cur < up && cur < down && cur < left && cur < right) {
        local_minima_counter[i]++;
      }
    }
  }

  // ------------------------------------------------------------
  // Send results to rank 0 and print results on rank 0
  // ------------------------------------------------------------

  int *global_counter = NULL;
  if (rank == 0) {
    global_counter = malloc(sizeof(int) * N);
  }

  MPI_Gather(
    local_minima_counter, row_per_proc, MPI_INT,
    global_counter, row_per_proc, MPI_INT,
    0, MPI_COMM_WORLD
  );

  if (rank == 0) {
    for (int i = 0; i < N; i++) {
      printf("Row: %d, local minima: %d\n", i, global_counter[i]);
    }
  }

  // ------------------------------------------------------------
  // Free allocated memory
  // ------------------------------------------------------------

  free(global_counter);
  free(upper_next_edge);
  free(bottom_prev_edge);
  free(local_minima_counter);
  free(local);
 

  MPI_Finalize();
  return 0;
}