#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>

#define SIZE 100000000
#define NUM_THREADS 4

long long arr[SIZE];
long long partialSums[NUM_THREADS] = {0}; // Array to store partial sums for each thread //

// Entry function for each thread
void* sumPart(void* arg)
{
    int thread_id = *(int*)arg;
    int chunk_size = SIZE / NUM_THREADS;
    int start_index = thread_id * chunk_size;
    int end_index = start_index + chunk_size;

    if (thread_id == NUM_THREADS - 1) {
        end_index = SIZE;
    }

    long long local_sum = 0;
    for (int i = start_index; i < end_index; i++) {
        local_sum += arr[i];
    }
    partialSums[thread_id] = local_sum;

    return NULL;
}

int main()
{
    for (int i = 0; i < SIZE; i++) {
        arr[i] = i + 1;
    }

    pthread_t threads[NUM_THREADS];
    int thread_ids[NUM_THREADS];

    for (int i = 0; i < NUM_THREADS; i++) {
        thread_ids[i] = i;
        pthread_create(&threads[i], NULL, sumPart, &thread_ids[i]);
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    long long totalSum = 0;
    for (int i = 0; i < NUM_THREADS; i++) {
        totalSum += partialSums[i];
    }

    printf("Total Sum: %lld\n", totalSum);

    return 0;
}
