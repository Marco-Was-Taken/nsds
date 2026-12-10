#include <mpi.h>
#include <stddef.h>
#include <stdio.h>

/*
 * Template 10 — Custom Derived Datatypes & User-Defined Reduction Ops
 * (Lecture 2 Slide 6 + Lecture 3 Slide 7 — Useful for Labs & Exams)
 *
 * Demonstrates:
 *  1. MPI_Type_create_struct + MPI_Type_commit + MPI_Type_free:
 *     Sending a C struct safely across processes (handling struct padding via offsetof).
 *  2. MPI_Op_create + MPI_Op_free:
 *     Registering a custom associative/commutative reduction operator on the struct.
 *
 * Usage:
 *   .\mpi\run-mpi.ps1 -CFile .\mpi\mpi-lab-template\src\10_custom_datatypes_and_ops.c -NumProcs 4
 */

typedef struct {
    int id;
    double value;
    int count;
} Measurement;

/* User-defined MPI reduction callback: merges two arrays of Measurement (sum values & counts, keep min id) */
static void merge_measurements(void *invec, void *inoutvec, int *len, MPI_Datatype *datatype) {
    (void)datatype;
    const Measurement *in = (const Measurement *)invec;
    Measurement *inout = (Measurement *)inoutvec;

    for (int i = 0; i < *len; i++) {
        if (in[i].id < inout[i].id) {
            inout[i].id = in[i].id;
        }
        inout[i].value += in[i].value;
        inout[i].count += in[i].count;
    }
}

int main(int argc, char *argv[]) {
    int rank, size;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    /* 1. Build a portable MPI derived datatype for Measurement */
    MPI_Datatype mpi_measurement_type;
    int block_lengths[3] = {1, 1, 1};
    MPI_Aint displacements[3] = {
        offsetof(Measurement, id),
        offsetof(Measurement, value),
        offsetof(Measurement, count)
    };
    MPI_Datatype field_types[3] = {MPI_INT, MPI_DOUBLE, MPI_INT};

    MPI_Type_create_struct(3, block_lengths, displacements, field_types, &mpi_measurement_type);
    MPI_Type_commit(&mpi_measurement_type);

    /* 2. Register custom commutative reduction operator */
    MPI_Op mpi_merge_op;
    MPI_Op_create(merge_measurements, /* commute = */ 1, &mpi_merge_op);

    /* 3. Each process creates a Measurement and reduces across all processes */
    Measurement local_m;
    local_m.id = rank + 10;
    local_m.value = (rank + 1) * 2.5;
    local_m.count = 1;

    Measurement global_m = {0, 0.0, 0};
    MPI_Reduce(&local_m, &global_m, 1, mpi_measurement_type, mpi_merge_op, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        printf("[Custom Type & Op] Reduced across %d ranks: min_id=%d, total_value=%.2f, total_count=%d\n",
               size, global_m.id, global_m.value, global_m.count);
    }

    /* 4. Free custom resources before MPI_Finalize */
    MPI_Op_free(&mpi_merge_op);
    MPI_Type_free(&mpi_measurement_type);

    MPI_Finalize();
    return 0;
}
