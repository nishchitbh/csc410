#include <stdio.h>

#define N 1000000000 // intervals

double f(double x)
{
    return 4.0 / (1.0 + x * x); // Function to integrate
}

double trapezoidalRule()
{
    double h = 1.0 / N;
    double sum = (f(0.0) + f(1.0)) / 2.0;
    for (int i = 1; i < N; i++)
    {
        double x = i * h;
        sum += f(x);
    }
    return h * sum;
}

int main()
{
    double pi = trapezoidalRule();
    printf("Estimated value of π: %f\n", pi);
    return 0;
}
