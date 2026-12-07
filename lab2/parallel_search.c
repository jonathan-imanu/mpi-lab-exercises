#include <mpi.h>
#include <stdio.h>

int main(int argc, char *argv[]) {
  const int N = 300;
  int i, target;
  int b[N];
  int rank, size;
  MPI_Init(&argc, &argv);
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  int counts[size], offsets[size];
  int offset = 0;
  for (i = 0; i < size; ++i) {
    offsets[i] = offset;
    counts[i] = N / size + (i < N % size);
    offset += counts[i];
  }
  int count = counts[rank];
  int chunk[N];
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
  }
  MPI_Bcast(&target, 1, MPI_INT, 0, MPI_COMM_WORLD);
  MPI_Scatterv(b, counts, offsets, MPI_INT, chunk, count, MPI_INT, 0,
               MPI_COMM_WORLD);

  long long sum = 0, total_sum;
  /* Search the b array and output the target locations */
  int matches = 0;
  for (i = 0; i < count; ++i) {
    sum += chunk[i];
    if (chunk[i] == target)
      chunk[matches++] = offsets[rank] + i + 1;
  }
  MPI_Reduce(&sum, &total_sum, 1, MPI_LONG_LONG_INT, MPI_SUM, 0,
             MPI_COMM_WORLD);
  MPI_Gather(&matches, 1, MPI_INT, counts, 1, MPI_INT, 0, MPI_COMM_WORLD);
  int total = 0;
  if (rank == 0) {
    for (i = 0; i < size; ++i) {
      offsets[i] = total;
      total += counts[i];
    }
  }
  MPI_Gatherv(chunk, matches, MPI_INT, b, counts, offsets, MPI_INT, 0,
              MPI_COMM_WORLD);
  if (rank == 0) {
    FILE *outfile = fopen("found.data", "w");
    if (!outfile) {
      perror("found.data");
      MPI_Abort(MPI_COMM_WORLD, 1);
    }
    fprintf(outfile, "Target: %d\n", target);
    for (i = 0; i < total; ++i)
      fprintf(outfile, "%d\n", b[i]);
    fprintf(outfile, "Count: %d\nAverage input value: %.6f\n", total,
            (double)total_sum / N);
    fclose(outfile);
  }
  MPI_Finalize();
  return 0;
}
