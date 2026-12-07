#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#ifndef DARTS
#define DARTS 50000
#endif
#define ROUNDS 10

static double coordinate(void)
{
    return 2.0 * rand() / (RAND_MAX + 1.0) - 1.0;
}

int main(int argc, char **argv)
{
    int rank, size, total_hits = 0;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    srand(rank + 1);
    int throws = DARTS / size + (rank < DARTS % size);
    for (int round = 1; round <= ROUNDS; ++round) {
        int hits = 0;
        for (int i = 0; i < throws; ++i) {
            double x = coordinate();
            double y = coordinate();
            hits += x*x + y*y <= 1.0;
        }
        if (rank == 0) {
            total_hits += hits;
            for (int source = 1; source < size; ++source) {
                MPI_Recv(&hits, 1, MPI_INT, source, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                total_hits += hits;
            }
            printf("After %d throws, average value of pi = %.8f\n",
                   DARTS * round, 4.0 * total_hits / (DARTS * round));
        } else {
            MPI_Send(&hits, 1, MPI_INT, 0, 0, MPI_COMM_WORLD);
        }
    }
    MPI_Finalize();
    return 0;
}
