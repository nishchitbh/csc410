#include <stdio.h>
#include <omp.h>

#define N 1000000000 // intervals

double f(double x)
{
    return 4.0 / (1.0 + x * x); // Function to integrate
}

double trapezoidalRule()
{
    double h = 1.0 / N;
    double sum = (f(0.0) + f(1.0)) / 2.0;
#pragma omp parallel for num_threads(2) reduction(+ : sum)
    for (int i = 1; i < N; i++)
    {
        double x = i * h;
        sum += f(x);
    }
    return h * sum;
}

int main()
{
    double start_time = omp_get_wtime();
    double pi = trapezoidalRule();
    double end_time = omp_get_wtime();
    printf("Estimated value of pi: %.12f\n", pi);
    printf("Time taken: %.8f seconds\n",
           end_time - start_time);
    return 0;
}
