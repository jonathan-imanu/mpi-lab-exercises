/*
  STL file format

  UINT8[80] – Header
  UINT32 – Number of triangles

  foreach triangle
  REAL32[3] – Normal vector
  REAL32[3] – Vertex 1
  REAL32[3] – Vertex 2
  REAL32[3] – Vertex 3
  UINT16 – Attribute byte count
  end

  (see https://en.wikipedia.org/wiki/STL_(file_format)

*/

#include <limits.h>
#include <mpi.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STL_HDR_SIZE 80

typedef struct {
  float n[3];      /* Normal vector */
  float v1[3];     /* Vertex 1 */
  float v2[3];     /* Vertex 2 */
  float v3[3];     /* Vertex 3 */
  uint16_t attrib; /* Attribute byte count */
} __attribute__((packed)) stl_triangle_t;

typedef struct {
  char hdr[STL_HDR_SIZE]; /* Header */
  uint32_t n_tri;         /* Number of triangles */
  int count;
  MPI_Offset offset;
  stl_triangle_t *tri; /* Triangles */
} stl_model_t;

void stl_read(const char *fname, stl_model_t *model, MPI_Datatype triangle) {
  MPI_File fp;
  int pe_size, pe_rank;

  MPI_Comm_size(MPI_COMM_WORLD, &pe_size);
  MPI_Comm_rank(MPI_COMM_WORLD, &pe_rank);

  if (MPI_File_open(MPI_COMM_WORLD, fname, MPI_MODE_RDONLY, MPI_INFO_NULL,
                    &fp) != MPI_SUCCESS)
    MPI_Abort(MPI_COMM_WORLD, 1);
  MPI_File_set_errhandler(fp, MPI_ERRORS_ARE_FATAL);

  if (pe_rank == 0)
    printf("Reading STL file: %s\n", fname);

  /* Read STL header */
  MPI_File_read_at_all(fp, 0, model->hdr, STL_HDR_SIZE, MPI_CHAR,
                       MPI_STATUS_IGNORE);

  /* Make sure it's a binary STL file */
  if (strncmp(model->hdr, "solid", 5) == 0) {
    fprintf(stderr, "ASCII STL files not supported!\n");
    MPI_Abort(MPI_COMM_WORLD, 1);
  }

  /* Read how many triangles the file contains */
  MPI_File_read_at_all(fp, STL_HDR_SIZE, &model->n_tri, 1, MPI_UINT32_T,
                       MPI_STATUS_IGNORE);
  if (pe_rank == 0)
    printf("Found: %u triangles\n", model->n_tri);

  /* Allocate memory for triangles, and read them */
  uint32_t per_rank = model->n_tri / pe_size;
  int extra = model->n_tri % pe_size;
  uint32_t count = per_rank + (pe_rank < extra);
  if (count > INT_MAX)
    MPI_Abort(MPI_COMM_WORLD, 1);
  model->count = count;
  MPI_Offset first =
      (MPI_Offset)pe_rank * per_rank + (pe_rank < extra ? pe_rank : extra);
  model->offset =
      STL_HDR_SIZE + sizeof(uint32_t) + first * sizeof(stl_triangle_t);
  MPI_Offset file_size;
  MPI_File_get_size(fp, &file_size);
  if (file_size !=
      (MPI_Offset)(STL_HDR_SIZE + sizeof(uint32_t) +
                   (MPI_Offset)model->n_tri * sizeof(stl_triangle_t)))
    MPI_Abort(MPI_COMM_WORLD, 1);
  model->tri = malloc((count ? count : 1) * sizeof(stl_triangle_t));
  if (!model->tri)
    MPI_Abort(MPI_COMM_WORLD, 1);
  MPI_File_read_at_all(fp, model->offset, model->tri, model->count, triangle,
                       MPI_STATUS_IGNORE);

  MPI_File_close(&fp);
  if (pe_rank == 0)
    printf("Done\n");
}

void stl_write(const char *fname, stl_model_t *model, MPI_Datatype triangle) {
  MPI_File fp;
  int pe_rank;

  MPI_Comm_rank(MPI_COMM_WORLD, &pe_rank);

  if (MPI_File_open(MPI_COMM_WORLD, fname, MPI_MODE_CREATE | MPI_MODE_WRONLY,
                    MPI_INFO_NULL, &fp) != MPI_SUCCESS)
    MPI_Abort(MPI_COMM_WORLD, 1);
  MPI_File_set_errhandler(fp, MPI_ERRORS_ARE_FATAL);
  MPI_File_set_size(fp, 0);
  if (pe_rank == 0)
    printf("Writing STL file: %s\n", fname);

  /* Write STL header */
  MPI_File_write_at_all(fp, 0, model->hdr, pe_rank == 0 ? STL_HDR_SIZE : 0,
                        MPI_CHAR, MPI_STATUS_IGNORE);

  /* Write number of triangles */
  MPI_File_write_at_all(fp, STL_HDR_SIZE, &model->n_tri, pe_rank == 0,
                        MPI_UINT32_T, MPI_STATUS_IGNORE);

  /* Write all triangles */
  MPI_File_write_at_all(fp, model->offset, model->tri, model->count, triangle,
                        MPI_STATUS_IGNORE);

  MPI_File_close(&fp);
  if (pe_rank == 0)
    printf("Done\n");
}

int main(int argc, char **argv) {
  stl_model_t model;

  MPI_Init(&argc, &argv);

  _Static_assert(sizeof(stl_triangle_t) == 50,
                 "Binary STL requires 50-byte triangles");
  MPI_Datatype triangle;
  MPI_Type_contiguous(sizeof(stl_triangle_t), MPI_BYTE, &triangle);
  MPI_Type_commit(&triangle);
  stl_read("./data/sphere.stl", &model, triangle);
  stl_write("out.stl", &model, triangle);
  MPI_Type_free(&triangle);
  free(model.tri);

  MPI_Finalize();

  return 0;
}
