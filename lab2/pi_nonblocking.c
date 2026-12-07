#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

void srandom(unsigned seed);
int dboard(int darts);
#ifndef DARTS
#define DARTS 50000 /* number of throws at dartboard */
#endif
#define ROUNDS 10 /* number of times "darts" is iterated */
#define MASTER 0  /* task ID of master task */

int main(int argc, char *argv[]) {
  int rank, size;
  MPI_Init(&argc, &argv);
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  srandom(rank + 1);
  int darts = DARTS / size + (rank < DARTS % size);
  double avepi = 0;
  MPI_Request pending = MPI_REQUEST_NULL;
  int outgoing;
  for (int i = 0; i < ROUNDS; i++) {
    int score = dboard(darts);
    if (rank == MASTER) {
      int total = score;
      for (int source = 1; source < size; source++) {
        MPI_Recv(&score, 1, MPI_INT, source, 0, MPI_COMM_WORLD,
                 MPI_STATUS_IGNORE);
        total += score;
      }
      /* calculate pi */
      double pi = 4.0 * total / DARTS;
      /* Master calculates the average value of pi over all iterations */
      avepi = ((avepi * i) + pi) / (i + 1);
      printf("After %d throws, average value of pi = %.8f\n", DARTS * (i + 1),
             avepi);
    } else {
      MPI_Wait(&pending, MPI_STATUS_IGNORE);
      outgoing = score;
      MPI_Isend(&outgoing, 1, MPI_INT, MASTER, 0, MPI_COMM_WORLD, &pending);
    }
  }
  MPI_Wait(&pending, MPI_STATUS_IGNORE);
  MPI_Finalize();
  return 0;
}

/******************************************************************************
 * FILE: dboard.c
 * DESCRIPTION:
 *   Used in pi calculation example codes.
 *   See mpi_pi_send.c and mpi_pi_reduce.c
 *   Throw darts at board.  Done by generating random numbers
 *   between 0 and 1 and converting them to values for x and y
 *   coordinates and then testing to see if they "land" in
 *   the circle."  If so, score is incremented.
 * AUTHOR: unknown
 * LAST REVISED: 04/14/05 Blaise Barney
 ****************************************************************************/
/*
Explanation of constants and variables used in this function:
  darts       = number of throws at dartboard
  score       = number of darts that hit circle
  n           = index variable
  r           = random number between 0 and 1
  x_coord     = x coordinate, between -1 and 1
  x_sqr       = square of x coordinate
  y_coord     = y coordinate, between -1 and 1
  y_sqr       = square of y coordinate
*/

#define sqr(x) ((x) * (x))
long random(void);

int dboard(int darts) {
  double x_coord, y_coord, r;
  int score, n;
  unsigned int cconst; /* must be 4-bytes in size */
  /*************************************************************************
   * The cconst variable must be 4 bytes. We check this and bail if it is
   * not the right size
   ************************************************************************/
  if (sizeof(cconst) != 4) {
    printf("Wrong data size for cconst variable in dboard routine!\n");
    printf("See comments in source file. Quitting.\n");
    exit(1);
  }
  cconst = 1U << 31;
  score = 0;

  /* "throw darts at board" */
  for (n = 1; n <= darts; n++) {
    /* generate random numbers for x and y coordinates */
    r = (double)random() / cconst;
    x_coord = (2.0 * r) - 1.0;
    r = (double)random() / cconst;
    y_coord = (2.0 * r) - 1.0;

    /* if dart lands in circle, increment score */
    if ((sqr(x_coord) + sqr(y_coord)) <= 1.0)
      score++;
  }

  return score;
}
