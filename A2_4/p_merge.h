#ifndef PARALLEL_SORTS_H
#define PARALLEL_SORTS_H
#define NUM_THREADS 4
#define MAX_DEPTH 4
#define SIZE 100000
#define MAX_VAL 100000 // max random number

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>

typedef struct
{
    int *arr;
    int left;
    int right;
    int level;
} thread_data_t;

void merge(int *arr, int l, int m, int r);
void merge_sort_seq(int *arr, int l, int r);
void merge_pool_init(void);

void merge_sort_p1(int *arr, int l, int r);
void *parallel_merge_sort1(void *arg);
void merge_sort_p2(int *arr, int l, int r);
void *parallel_merge_sort2(void *arg);
void merge_sort_p3(int *arr, int l, int r);
void *parallel_merge_sort3(void *arg);

void printArray(int *arr, int n);
double time_diff_ms(struct timespec start, struct timespec end);

#endif
