#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

enum { ROWS = 100, COLS = 200, STEPS = 500 };

int main(int argc, char **argv)
{
    int rank, size;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    if (size != 2) {
        if (rank == 0)
            fprintf(stderr, "Game of Life requires two ranks\n");
        MPI_Finalize();
        return 1;
    }
    printf("Rank %d of %d owns rows %d through %d\n", rank, size,
           rank * ROWS + 1, (rank + 1) * ROWS);

    static int grids[2][ROWS + 2][COLS];
    int (*current)[COLS] = grids[0];
    int (*next)[COLS] = grids[1];
    if (rank == 0) {
        /* Generate both halves in serial order to reproduce the starting board. */
        for (int half = 0; half < 2; ++half) {
            for (int row = 1; row <= ROWS; ++row) {
                int *cells = half == 0 ? current[row] : current[0];
                for (int col = 0; col < COLS; ++col)
                    cells[col] = rand() / ((float)RAND_MAX + 1) >= 0.5;
                if (half == 1)
                    MPI_Send(cells, COLS, MPI_INT, 1, 0, MPI_COMM_WORLD);
            }
        }
    } else {
        for (int row = 1; row <= ROWS; ++row)
            MPI_Recv(current[row], COLS, MPI_INT, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }

    int peer = 1 - rank;
    for (int step = 0; step < STEPS; ++step) {
        MPI_Sendrecv(current[1], COLS, MPI_INT, peer, 1,
                     current[ROWS + 1], COLS, MPI_INT, peer, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Sendrecv(current[ROWS], COLS, MPI_INT, peer, 2,
                     current[0], COLS, MPI_INT, peer, 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        for (int row = 1; row <= ROWS; ++row) {
            for (int col = 0; col < COLS; ++col) {
                int left = (col + COLS - 1) % COLS;
                int right = (col + 1) % COLS;
                int neighbors = current[row - 1][left] + current[row - 1][col] + current[row - 1][right]
                              + current[row][left]                             + current[row][right]
                              + current[row + 1][left] + current[row + 1][col] + current[row + 1][right];
                next[row][col] = neighbors == 3 || (neighbors == 2 && current[row][col]);
            }
        }
        int (*swap)[COLS] = current;
        current = next;
        next = swap;
    }

    int live = 0;
    for (int row = 1; row <= ROWS; ++row)
        for (int col = 0; col < COLS; ++col)
            live += current[row][col];

    if (rank == 0) {
        int other;
        MPI_Recv(&other, 1, MPI_INT, peer, 3, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        printf("Number of live cells = %d\n", live + other);
    } else {
        MPI_Send(&live, 1, MPI_INT, peer, 3, MPI_COMM_WORLD);
    }
    MPI_Finalize();
    return 0;
}
