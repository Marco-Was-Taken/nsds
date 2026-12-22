#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>


/**
 * Group number:
 *
 * Group members
 * Member 1
 * Member 2
 * Member 3
 *
 **/


// Set DEBUG 1 if you want car movement to be deterministic
#define DEBUG 1

const int num_segments = 256;


const int num_iterations = 1000;
const int count_every = 10;


const double alpha = 0.5;
const int max_in_per_sec = 10;


// Returns the number of car that enter the first segment at a given iteration.
int create_random_input() {
#if DEBUG
  return 1;
#else
  return rand() % max_in_per_sec;
#endif
}


// Returns 1 if a car needs to move to the next segment at a given iteration, 0 otherwise.
int move_next_segment() {
#if DEBUG
  return 1;
#else
  return ((double) rand() / RAND_MAX) < alpha ? 1 : 0;
#endif
}

int count_moving_cars(int num_cars) {
  int moving = 0;
  for (int i = 0; i < num_cars; i++) {
    moving += move_next_segment();
  }
  return moving;
}

void shiftRightAndInsert(int arr[], int size, int insert_element) {
  for (int i = size - 1; i > 0; i--) {
    int moving = count_moving_cars(arr[i - 1]);
    arr[i - 1] -= moving;
    arr[i] += moving;
  }

  arr[0] += insert_element;
}

int array_sum(int arr[], int size){
   if (size < 1) return 0;

  int sum = 0;

  for (int i = 0; i < size; i++) {
      sum += arr[i];
  }

  return sum;
}

int main(int argc, char** argv) { 
  MPI_Init(NULL, NULL);


  int rank;
  int num_procs;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &num_procs);
  srand(time(NULL) + rank);
  
  int next = (rank + 1) % num_procs;
  int prev = (rank - 1 + num_procs) % num_procs;

  int seg_per_proc = num_segments / num_procs;
  int entering_cars = 0;
  int *segments = calloc(seg_per_proc, sizeof(int));

  // Simulate for num_iterations iterations
  for (int it = 0; it < num_iterations; ++it) {
    // Cars leaving the last local segment
    int outgoing = count_moving_cars(segments[seg_per_proc - 1]);
    segments[seg_per_proc - 1] -= outgoing;

    if (rank != num_procs - 1) {
      MPI_Send(
        &outgoing, 1, MPI_INT,
        next, 0, MPI_COMM_WORLD
      );
    }

    if (rank == 0) {
      entering_cars = create_random_input();
    } else {
      MPI_Recv(
        &entering_cars, 1, MPI_INT,
        prev, MPI_ANY_TAG, MPI_COMM_WORLD, MPI_STATUS_IGNORE
      );
    }

    shiftRightAndInsert(segments, seg_per_proc, entering_cars);

    // When needed, compute the overall sum
    if (it%count_every == 0) {
      int global_sum = 0;
      int local_sum = array_sum(segments, seg_per_proc);

      // TODO compute global sum
      MPI_Reduce(
        &local_sum,
        &global_sum, 1, MPI_INT,
        MPI_SUM,
        0, MPI_COMM_WORLD
      );

      if (rank == 0) {
	      printf("Iteration: %d, sum: %d\n", it, global_sum);
      }
    }
  }


  // TODO deallocate dynamic variables, if needed
  free(segments);
  
  MPI_Finalize();
}