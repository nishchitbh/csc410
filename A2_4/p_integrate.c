#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define N 1000000000 // intervals
#define NUM_THREADS 4
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

double f(double x)
{
    return 4.0 / (1.0 + x * x);
}
// use this shared global variable
double total_sum = 0.0;

/* notes:
n = number of trapezoids
a = starting range, b = ending range
h = (b - a)/n : width of a trapezoid
i = a to b
    area = (f(a + i*h) + f(a+h))*h/2
    sum += area
*/

typedef struct
{
    double a;
    int thread_id;
    double h;
} Data;

void *parallel_trapezoidalRule(void *arg)
{
    Data *args = (Data *)arg;
    int start = args->thread_id * N / NUM_THREADS;
    int end = (args->thread_id + 1) * N / NUM_THREADS;
    double temp = 0;
    for (int i = start; i < end; i++)
    {
        double x = args->a + i * args->h;
        temp += (f(x) + f(x + args->h)) / 2.0;
    }
    pthread_mutex_lock(&mutex);
    total_sum += temp * args->h;
    pthread_mutex_unlock(&mutex);
    return NULL;
}

int main(int argc, char *argv[])
{
    pthread_t threads[NUM_THREADS];
    Data data[NUM_THREADS];
    double a = atof(argv[1]), b = atof(argv[2]);
    double h = (b - a) / N;
    for (int i = 0; i < NUM_THREADS; i++)
    {
        data[i] = (Data){a, i, h};
        pthread_create(&threads[i], NULL, parallel_trapezoidalRule, &data[i]);
    }
    for (int i = 0; i < NUM_THREADS; i++)
    {
        pthread_join(threads[i], NULL);
    }
    printf("Result of numerical integration: %f\n", total_sum);
    pthread_mutex_destroy(&mutex);
    return 0;
}
