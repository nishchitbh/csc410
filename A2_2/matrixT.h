#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define N 1000  // Size of the matrix
#define NUM_THREADS 4  // Number of threads

int **A, **B, **C;  // Global matrices

// Structure to hold information for each thread
typedef struct
{
    int thread_id;
    int num_rows;  // Number of rows each thread will handle
} thread_data_t;

// Function for each thread to perform matrix multiplication

void* matrixMultiplyThread(void* arg)
{
    thread_data_t* data = (thread_data_t*)arg;
    int start_row = data->thread_id * data->num_rows;
    int end_row = start_row + data->num_rows;

    if (data->thread_id == NUM_THREADS - 1) {
        end_row = N;
    }

    for (int i = start_row; i < end_row; ++i) {
        for (int j = 0; j < N; ++j) {
            int row_column_sum = 0;
            for (int k = 0; k < N; ++k) {
                row_column_sum += A[i][k] * B[k][j];
            }
            C[i][j] = row_column_sum;
        }
    }

    return NULL;
}

void displayMatrix(int** matrix, int n)
{
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            printf("%d ", matrix[i][j]);
        }
        printf("\n");
    }
}
