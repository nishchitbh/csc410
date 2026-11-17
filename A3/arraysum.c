#include <stdio.h>
#include <stdlib.h>
#include <omp.h>

#define SIZE 1000000000

long long sumArray(int arr[], int size)
{
    long long sum=0;
    double start_time = omp_get_wtime();
    #pragma omp parallel for num_threads(9) reduction(+:sum)
    for(int i = 0; i<size; i++)
    {
        sum += arr[i];
    }
    double end_time = omp_get_wtime();
    printf("Time taken: %.8f seconds \n", end_time - start_time);
    return sum;
}

int main()
{
    int *arr = malloc((size_t)SIZE * sizeof(int));
    for (int i = 0; i < SIZE; i++) {
        arr[i] = i + 1;
    }

    long long totalSum = sumArray(arr, SIZE);
    printf("Total Sum: %lld\n", totalSum);

    return 0;
}
