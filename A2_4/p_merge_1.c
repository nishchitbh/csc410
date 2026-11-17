#include "p_merge.h"

typedef struct
{
    int *arr;
    int l;
    int r;
} Args;
void merge(int *arr, int l, int m, int r)
{
    int n1 = m - l + 1;
    int n2 = r - m;

    int *L = (int *)malloc(n1 * sizeof(int));
    int *R = (int *)malloc(n2 * sizeof(int));

    for (int i = 0; i < n1; i++)
        L[i] = arr[l + i];
    for (int i = 0; i < n2; i++)
        R[i] = arr[m + 1 + i];

    int i = 0, j = 0, k = l;
    while (i < n1 && j < n2)
    {
        if (L[i] <= R[j])
            arr[k++] = L[i++];
        else
            arr[k++] = R[j++];
    }
    while (i < n1)
        arr[k++] = L[i++];
    while (j < n2)
        arr[k++] = R[j++];

    free(L);
    free(R);
}

void merge_sort_seq(int *arr, int l, int r)
{
    if (l < r)
    {
        int m = (l + r) / 2;
        merge_sort_seq(arr, l, m);
        merge_sort_seq(arr, m + 1, r);
        merge(arr, l, m, r);
    }
}

void *parallel_merge_sort1(void *arg)
{
    Args *args = (Args *)arg;
    merge_sort_seq(args->arr, args->l, args->r);
    return NULL;
}
void *parallel_merge(void *arg)
{
    Args *args = (Args *)arg;
    int m = (args->l + args->r) / 2;
    merge(args->arr, args->l, m, args->r);
}

void merge_sort_p1(int *arr, int l, int r)
{
    pthread_t threads[NUM_THREADS];
    int divisions = SIZE / NUM_THREADS;
    Args args[NUM_THREADS];
    long long length = r - l + 1;
    for (int i = 0; i < NUM_THREADS; i++)
    {
        long long start = l + (long long)i * length / NUM_THREADS;
        long long end = l + (long long)(i + 1) * length / NUM_THREADS - 1;
        args[i] = (Args){arr, start, end};
        pthread_create(&threads[i], NULL, parallel_merge_sort1, &args[i]);
    }
    for (int i = 0; i < NUM_THREADS; i++)
    {
        pthread_join(threads[i], NULL);
    }
    for (int i = 1; i < NUM_THREADS; i++)
    {
        merge(arr, args[0].l, args[i - 1].r, args[i].r);
    }
}

void printArray(int *arr, int n)
{
    for (int i = 0; i < n; i++)
        printf("%d ", arr[i]);
    printf("\n");
}

double time_diff_ms(struct timespec start, struct timespec end)
{
    return (end.tv_sec - start.tv_sec) * 1000.0 +
           (end.tv_nsec - start.tv_nsec) / 1000000.0;
}
