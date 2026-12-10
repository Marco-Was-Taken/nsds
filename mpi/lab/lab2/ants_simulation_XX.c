#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <mpi.h>
#include <math.h>

/*
 * Group number: XX
 *
 * Group members
 *  - Student 1
 *  - Student 2
 *  - Student 3
 */

const float min = 0;
const float max = 1000;
const float len = max - min;
const int num_ants = 8 * 1000 * 1000;
const int num_food_sources = 10;
const int num_iterations = 500;

float random_position() {
  return min + (float) (((double) rand() / RAND_MAX) * (max - min));
}

/*
 * Process 0 invokes this function to initialize food sources.
 */
void init_food_sources(float* food_sources) {
  for (int i=0; i<num_food_sources; i++) {
    food_sources[i] = random_position();
  }
}

/*
 * Process 0 invokes this function to initialize the position of ants.
 */
void init_ants(float* ants) {
  for (int i=0; i<num_ants; i++) {
    ants[i] = random_position();
  }
}

float find_f1(float * food_sources, float position_of_ant){
  float distance;
  float min_distance = (float) food_sources[0] - position_of_ant;

  for (int i = 1; i < num_food_sources; i++){
    distance =  food_sources[i] - position_of_ant;
    if(fabs(distance) < fabs(min_distance)){
      min_distance = distance;
    }
  }

  return 0.01 * min_distance;

}

float find_f2(float position_of_ant, double center){
  return 0.012 * (center - position_of_ant);
}

double compute_centre(float * global_ants){

  double sum = 0;
  for(int i = 0; i < num_ants; i++){
    sum += global_ants[i];
  }

  return sum / num_ants;
}

int main() {
  MPI_Init(NULL, NULL);
    
  int rank;
  int num_procs;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &num_procs);

  int ants_per_procs = num_ants / num_procs;

  if (num_ants % num_procs != 0) {
    if (rank == 0) printf("The number of ants must be a multiple of the number of processes.\n");
    MPI_Finalize();
    return 0;

  }
  
  srand(rank);

  // Allocate space in each process for food sources and ants
  float *food_sources = malloc(num_food_sources* sizeof(float));

  float *local_ants = malloc(ants_per_procs * sizeof(float));


  float * global_ants = rank == 0? malloc(num_ants * sizeof(float)) : NULL;

  
  // Process 0 initializes food sources and ants
  if(rank == 0){
    init_food_sources(food_sources);
    init_ants(global_ants);
  }


  // Process 0 distributes food sources and ants
  MPI_Bcast(
    food_sources, num_food_sources, MPI_FLOAT,
    0, MPI_COMM_WORLD
  );

  MPI_Scatter(
    global_ants, ants_per_procs, MPI_FLOAT,
    local_ants, ants_per_procs, MPI_FLOAT, 0, MPI_COMM_WORLD
  );
 
  // Iterative simulation
  double center = rank == 0? compute_centre(global_ants) : 0; // TODO
  
  for (int iter=0; iter<num_iterations; iter++) {
    MPI_Bcast(
      &center, 1, MPI_FLOAT,
      0, MPI_COMM_WORLD
    );

    for(int i = 0; i< ants_per_procs; i++){
      float f2 = find_f2(local_ants[i], center);

      float f1 = find_f1(food_sources, local_ants[i]);

      local_ants[i] = local_ants[i] + f1 + f2;
    }
    
    MPI_Gather(
      local_ants, ants_per_procs, MPI_INT,
      global_ants, num_ants, MPI_INT, 0, MPI_COMM_WORLD 
    );

    if (rank == 0) {
      center = compute_centre(global_ants);
      printf("Iteration: %d - Average position: %f\n", iter, center);
    }
  }

  // Free memory
  free(food_sources);
  free(local_ants);
  free(global_ants);
  
  MPI_Finalize();
  return 0;
}
