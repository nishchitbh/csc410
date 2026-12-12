#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include <mpi.h>
void sieveOfEratosthenes(int n, int rank, int size, double start_time)
{
    int limit = (int)sqrt(n);
    int block = (n + 1 + size - 1) / size;
    int low = rank * block;
    int high = low + block - 1;
    if (high > n)
    {
        high = n;
    }
    bool *base = malloc((limit + 1) * sizeof(bool));
    bool *local = calloc(block, sizeof(bool));
    bool *is_prime = NULL;
    if (rank == 0)
    {
        is_prime = malloc((size_t)block * size * sizeof(bool));
    }
    if (!base || !local || (rank == 0 && !is_prime))
    {
        fprintf(stderr, "Memory allocation failed.\n");
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        exit(EXIT_FAILURE);
    }
    if (rank == 0)
    {
        for (int i = 0; i <= limit; i++)
        {
            base[i] = (i >= 2);
        }
        for (int p = 2; p * p <= limit; p++)
        {
            for (int i = p * p; i <= limit; i += p)
            {
                base[i] = false;
            }
        }
    }
    MPI_Bcast(base, limit + 1, MPI_C_BOOL, 0, MPI_COMM_WORLD);
    for (int i = low; i <= high; i++)
    {
        local[i - low] = (i >= 2);
    }
    for (int p = 2; p <= limit; p++)
    {
        if (base[p])
        {
            int first = ((low + p - 1) / p) * p;
            if (first < p * p)
            {
                first = p * p;
            }
            for (int i = first; i <= high; i += p)
            {
                local[i - low] = false;
            }
        }
    }
    MPI_Gather(local, block, MPI_C_BOOL, is_prime, block, MPI_C_BOOL,
               0, MPI_COMM_WORLD);

    if (rank == 0)
    {
        double end_time = MPI_Wtime();
        double elapsed_time = end_time - start_time;
        printf("Prime numbers up to %d are:\n", n);
        for (int i = 2; i <= n; i++)
        {
            if (is_prime[i])
                printf("%d ", i);
        }
        printf("\nElapsed time: %f seconds.\n", elapsed_time);
    }

    free(base);
    free(local);
    free(is_prime);
}

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);
    double start_time = MPI_Wtime();

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int n = 10000000;
    sieveOfEratosthenes(n, rank, size, start_time);

    MPI_Finalize();
    return 0;
}
