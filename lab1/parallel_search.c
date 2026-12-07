#include <mpi.h>
#include <stdio.h>

enum { N = 300 };

static int start(int rank, int size) {
  return rank * (N / size) + (rank < N % size ? rank : N % size);
}

int main(int argc, char *argv[]) {
  int i, target;
  int b[N];
  int rank, size;
  MPI_Init(&argc, &argv);
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  int offset = start(rank, size);
  int count = start(rank + 1, size) - offset;
  if (rank == 0) {
    /* File b.data has the target value on the first line
     The remaining 300 lines of b.data have the values for the b array */
    FILE *infile = fopen("b.data", "r");
    /* read in target */
    if (!infile || fscanf(infile, "%d", &target) != 1) {
      fprintf(stderr, "Cannot read target from b.data\n");
      MPI_Abort(MPI_COMM_WORLD, 1);
    }
    /* read in b array */
    for (i = 0; i < N; ++i) {
      if (fscanf(infile, "%d", &b[i]) != 1) {
        fprintf(stderr, "Missing integer at position %d\n", i + 1);
        MPI_Abort(MPI_COMM_WORLD, 1);
      }
    }
    fclose(infile);
    for (int dest = 1; dest < size; ++dest) {
      int first = start(dest, size);
      MPI_Send(&target, 1, MPI_INT, dest, 0, MPI_COMM_WORLD);
      MPI_Send(b + first, start(dest + 1, size) - first, MPI_INT, dest, 1,
               MPI_COMM_WORLD);
    }
  } else {
    MPI_Recv(&target, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    MPI_Recv(b, count, MPI_INT, 0, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
  }

  /* Search the b array and output the target locations */
  int matches = 0;
  for (i = 0; i < count; ++i)
    if (b[i] == target)
      b[matches++] = offset + i + 1;

  if (rank == 0) {
    FILE *outfile = fopen("found.data", "w");
    if (!outfile) {
      perror("found.data");
      MPI_Abort(MPI_COMM_WORLD, 1);
    }
    fprintf(outfile, "Target: %d\n", target);
    int total = 0;
    for (int source = 0; source < size; ++source) {
      if (source > 0) {
        MPI_Status status;
        MPI_Recv(b, N, MPI_INT, source, 2, MPI_COMM_WORLD, &status);
        MPI_Get_count(&status, MPI_INT, &matches);
      }
      for (i = 0; i < matches; ++i)
        fprintf(outfile, "%d\n", b[i]);
      total += matches;
    }
    fprintf(outfile, "Count: %d\n", total);
    fclose(outfile);
  } else {
    MPI_Send(b, matches, MPI_INT, 0, 2, MPI_COMM_WORLD);
  }
  MPI_Finalize();
  return 0;
}
