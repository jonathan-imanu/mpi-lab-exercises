#include <mpi.h>
#include <stdio.h>

int main(int argc, char **argv) {
  int rank, size, incoming = 0;
  MPI_Init(&argc, &argv);
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  MPI_Request receive = MPI_REQUEST_NULL;
  if (rank > 0) {
    MPI_Irecv(&incoming, 1, MPI_INT, rank - 1, 0, MPI_COMM_WORLD, &receive);
#ifndef NO_WAIT
    MPI_Wait(&receive, MPI_STATUS_IGNORE);
#endif
  }
  int value = incoming + 1;
  printf("Rank %d: %d\n", rank, value);
  if (rank + 1 < size) {
    MPI_Request send;
    MPI_Isend(&value, 1, MPI_INT, rank + 1, 0, MPI_COMM_WORLD, &send);
    MPI_Wait(&send, MPI_STATUS_IGNORE);
  }
  MPI_Wait(&receive, MPI_STATUS_IGNORE);
  MPI_Finalize();
  return 0;
}
