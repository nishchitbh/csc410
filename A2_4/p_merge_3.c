
#include "p_merge.h"

#define SORT 0
#define MERGE 1

typedef struct
{
    int task;
    int *arr;
    int l, m, r;
} Arg;

typedef struct
{
    Arg tasks[NUM_THREADS];

    int task_count;
    int next_task;
    int completed;
    int stop;

    pthread_t threads[NUM_THREADS];

    pthread_mutex_t mutex;
    pthread_cond_t work_ready;
    pthread_cond_t all_done;
} Pool;
Pool pool;
void *parallel_merge_sort3(void *arg)
{
    while (1)
    {
        pthread_mutex_lock(&pool.mutex);
        while (pool.next_task >= pool.task_count && !pool.stop)
            pthread_cond_wait(&pool.work_ready, &pool.mutex);
        if (pool.stop)
        {
            pthread_mutex_unlock(&pool.mutex);
            break;
        }
        Arg task = pool.tasks[pool.next_task++];
        pthread_mutex_unlock(&pool.mutex);
        if (task.task == SORT)
            merge_sort_seq(task.arr, task.l, task.r);
        else
            merge(task.arr, task.l, task.m, task.r);

        pthread_mutex_lock(&pool.mutex);

        pool.completed++;

        if (pool.completed == pool.task_count)
            pthread_cond_signal(&pool.all_done);

        pthread_mutex_unlock(&pool.mutex);
    }

    return NULL;
}
void merge_pool_init(void)
{
    pool.task_count = 0;
    pool.next_task = 0;
    pool.completed = 0;
    pool.stop = 0;

    pthread_mutex_init(&pool.mutex, NULL);
    pthread_cond_init(&pool.work_ready, NULL);
    pthread_cond_init(&pool.all_done, NULL);

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&pool.threads[i], NULL,
                       parallel_merge_sort3, NULL);
}
void run_round(int count)
{
    pthread_mutex_lock(&pool.mutex);

    pool.task_count = count;
    pool.next_task = 0;
    pool.completed = 0;

    pthread_cond_broadcast(&pool.work_ready);

    while (pool.completed < count)
        pthread_cond_wait(&pool.all_done, &pool.mutex);

    pthread_mutex_unlock(&pool.mutex);
}
void merge_sort_p3(int *arr, int l, int r)
{
    if (l >= r)
        return;

    int length = r - l + 1;
    int segments = NUM_THREADS;

    if (segments > length)
        segments = length;

    int bounds[segments + 1];
    for (int i = 0; i <= segments; i++)
        bounds[i] = l + (long long)i * length / segments;
    for (int i = 0; i < segments; i++)
    {
        pool.tasks[i] = (Arg){
            SORT, arr,
            bounds[i], 0, bounds[i + 1] - 1};
    }

    run_round(segments);

    for (int width = 1; width < segments; width *= 2)
    {
        int count = 0;

        for (int i = 0; i + width < segments; i += 2 * width)
        {
            int last = i + 2 * width;

            if (last > segments)
                last = segments;

            pool.tasks[count++] = (Arg){
                MERGE, arr,
                bounds[i],
                bounds[i + width] - 1,
                bounds[last] - 1};
        }

        run_round(count);
    }
}

void merge_pool_shutdown(void)
{
    pthread_mutex_lock(&pool.mutex);
    pool.stop = 1;
    pthread_cond_broadcast(&pool.work_ready);
    pthread_mutex_unlock(&pool.mutex);

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(pool.threads[i], NULL);

    pthread_mutex_destroy(&pool.mutex);
    pthread_cond_destroy(&pool.work_ready);
    pthread_cond_destroy(&pool.all_done);
}
