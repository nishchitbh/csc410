#include "p_merge.h"

typedef struct
{
    int *arr;
    int l;
    int r;
    int depth;
} Args;
void *parallel_merge_sort2(void *arg)
{
    Args *args = (Args *)arg;
    int *arr = args->arr;
    int l = args->l;
    int r = args->r;
    int depth = args->depth;
    if (l >= r)
        return NULL;
    if (depth >= MAX_DEPTH)
    {
        merge_sort_seq(arr, l, r);
        return NULL;
    }
    int m = l + (r - l) / 2;
    pthread_t left_thread;
    pthread_t right_thread;
    Args left_args = {arr, l, m, depth + 1};
    Args right_args = {arr, m + 1, r, depth + 1};
    pthread_create(&left_thread, NULL, parallel_merge_sort2, &left_args);
    pthread_create(&right_thread, NULL, parallel_merge_sort2, &right_args);
    pthread_join(left_thread, NULL);
    pthread_join(right_thread, NULL);
    merge(arr, l, m, r);
    return NULL;
}

void merge_sort_p2(int *arr, int l, int r)
{
    Args args = (Args){arr, l, r, 0};
    parallel_merge_sort2(&args);
}
