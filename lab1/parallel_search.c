#include <mpi.h>
#include <stdio.h>

enum { N = 300 };

static int start(int rank, int size)
{
    return rank * (N / size) + (rank < N % size ? rank : N % size);
}

int main(int argc, char **argv)
{
    int rank, size, target, values[N];
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int offset = start(rank, size);
    int count = start(rank + 1, size) - offset;
    if (rank == 0) {
        FILE *input = fopen("b.data", "r");
        if (!input || fscanf(input, "%d", &target) != 1) {
            fprintf(stderr, "Cannot read target from b.data\n");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        for (int i = 0; i < N; ++i) {
            if (fscanf(input, "%d", &values[i]) != 1) {
                fprintf(stderr, "Missing integer at position %d\n", i + 1);
                MPI_Abort(MPI_COMM_WORLD, 1);
            }
        }
        fclose(input);
        for (int dest = 1; dest < size; ++dest) {
            int first = start(dest, size);
            MPI_Send(&target, 1, MPI_INT, dest, 0, MPI_COMM_WORLD);
            MPI_Send(values + first, start(dest + 1, size) - first, MPI_INT,
                     dest, 1, MPI_COMM_WORLD);
        }
    } else {
        MPI_Recv(&target, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Recv(values, count, MPI_INT, 0, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }

    int matches = 0;
    for (int i = 0; i < count; ++i)
        if (values[i] == target)
            values[matches++] = offset + i + 1;

    if (rank == 0) {
        FILE *output = fopen("found.data", "w");
        if (!output) {
            perror("found.data");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        fprintf(output, "Target: %d\n", target);
        int total = 0;
        for (int source = 0; source < size; ++source) {
            if (source > 0) {
                MPI_Status status;
                MPI_Recv(values, N, MPI_INT, source, 2, MPI_COMM_WORLD, &status);
                MPI_Get_count(&status, MPI_INT, &matches);
            }
            for (int i = 0; i < matches; ++i)
                fprintf(output, "%d\n", values[i]);
            total += matches;
        }
        fprintf(output, "Count: %d\n", total);
        fclose(output);
    } else {
        MPI_Send(values, matches, MPI_INT, 0, 2, MPI_COMM_WORLD);
    }
    MPI_Finalize();
    return 0;
}
