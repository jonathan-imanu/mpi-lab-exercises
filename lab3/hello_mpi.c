#include <mpi.h>
#include <stdio.h>

int main(int argc, char *argv[]) {
  int myrank, size;

  MPI_Init(&argc, &argv);
  MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);
  char greeting[80];
  int length = snprintf(greeting, sizeof greeting,
                        "Processor %d of %d: Hello World!\n", myrank, size);
  MPI_Offset bytes = length, offset;
  MPI_Exscan(&bytes, &offset, 1, MPI_OFFSET, MPI_SUM, MPI_COMM_WORLD);
  if (myrank == 0)
    offset = 0;

  MPI_File file;
  if (MPI_File_open(MPI_COMM_WORLD, "hello.txt",
                    MPI_MODE_CREATE | MPI_MODE_WRONLY, MPI_INFO_NULL,
                    &file) != MPI_SUCCESS)
    MPI_Abort(MPI_COMM_WORLD, 1);
  MPI_File_set_errhandler(file, MPI_ERRORS_ARE_FATAL);
  MPI_File_set_size(file, 0);
  MPI_File_write_at(file, offset, greeting, length, MPI_CHAR,
                    MPI_STATUS_IGNORE);
  MPI_File_close(&file);

  MPI_Finalize();

  return 0;
}
