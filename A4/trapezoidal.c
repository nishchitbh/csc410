#include <stdio.h>
#include <mpi.h>

#define N 1000000000

double f(double x)
{
    return 4.0 / (1.0 + x * x);
}

double trapezoidalRule(int rank, int size)
{
    double h = 1.0 / N;
    double local_sum = 0.0;
    double total_sum = 0.0;

    for (int i = rank + 1; i < N; i += size)
    {
        double x = i * h;
        local_sum += f(x);
    }
    MPI_Reduce(&local_sum, &total_sum, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
    if (rank == 0)
    {
        total_sum += (f(0.0) + f(1.0)) / 2.0;
        return h * total_sum;
    }
    return 0, 0;
}
int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);
    double start_time = MPI_Wtime();
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    double pi = trapezoidalRule(rank, size);
    if (rank == 0)
    {
        double end_time = MPI_Wtime();
        printf("Estimated value of pi: %.12f\n", pi);
        printf("Time taken: %.8f seconds\n", end_time - start_time);
    }
    MPI_Finalize();
    return 0;
}

