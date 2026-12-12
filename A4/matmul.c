#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define N 1000

typedef int Row[N];

Row *allocateRows(int rows)
{
    Row *matrix = malloc((size_t)rows * sizeof(Row));
    if (matrix == NULL)
    {
        printf("Memory allocation failed!\n");
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        exit(EXIT_FAILURE);
    }
    return matrix;
}

void matrixMultiply(Row *A, Row *B, Row *C, int localRows)
{
    for (int i = 0; i < localRows; i++)
    {
        for (int j = 0; j < N; j++)
        {
            C[i][j] = 0;
            for (int k = 0; k < N; k++)
            {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}

void displayMatrix(Row *matrix)
{
    for (int i = 0; i < N; ++i)
    {
        for (int j = 0; j < N; ++j)
        {
            printf("%d ", matrix[i][j]);
        }
        printf("\n");
    }
}

int main(int argc, char **argv)
{
    int rank, size;
    MPI_Init(&argc, &argv);
    double start_time = MPI_Wtime();
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int remainingRows = N % size;
    int localRows = N / size;
    int elements_per_process = localRows * N;
    Row *A = NULL, *C = NULL;
    Row *B = allocateRows(N);
    Row *localA = allocateRows(localRows);
    Row *localC = allocateRows(localRows);

    if (rank == 0)
    {
        A = allocateRows(N);
        C = allocateRows(N);
        for (int i = 0; i < N; ++i)
        {
            for (int j = 0; j < N; ++j)
            {
                A[i][j] = 1;
                B[i][j] = 1;
            }
        }
    }
    MPI_Bcast(B, N * N, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Scatter(A, elements_per_process, MPI_INT, localA, elements_per_process, MPI_INT, 0, MPI_COMM_WORLD);
    matrixMultiply(localA, B, localC, localRows);
    MPI_Gather(localC, elements_per_process, MPI_INT, C, elements_per_process, MPI_INT, 0, MPI_COMM_WORLD);
    if (rank == 0)
    {
        if (remainingRows > 0)
        {
            int start = localRows * size;
            matrixMultiply(&A[start], B, &C[start], remainingRows);
        }
        double end_time = MPI_Wtime();
        double elapsed_time = end_time - start_time;
        printf("Elapsed time: %f seconds\n", elapsed_time);
        printf("Computed %d x %d using %d processes.\n",
               N, N, size);
        if (N <= 10)
        {
            displayMatrix(C);
        }
        else
        {
            printf("C[0][0] = %d\n", C[0][0]);
            printf("C[%d][%d] = %d\n", N - 1, N - 1, C[N - 1][N - 1]);
        }
    }
    free(A);
    free(B);
    free(C);
    free(localA);
    free(localC);
    MPI_Finalize();
    return 0;
}
