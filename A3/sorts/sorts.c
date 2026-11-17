#include "sorts.h"

// Merge Sort
void merge(int arr[], int left, int mid, int right)
{
    // This was much easier in Python
    int n1 = mid - left + 1;
    int n2 = right - mid;
    int L[n1];
    int R[n2];
    for (int i = 0; i < n1; i++)
        L[i] = arr[left + i];
    for (int i = 0; i < n2; i++)
        R[i] = arr[mid + 1 + i];
    int i = 0;
    int j = 0;
    int k = left;
    while (i < n1 && j < n2)
    {
        if (L[i] <= R[j])
        {
            arr[k] = L[i];
            i++;
        }
        else
        {
            arr[k] = R[j];
            j++;
        }

        k++;
    }
    while (i < n1)
    {
        arr[k] = L[i];
        i++;
        k++;
    }
    while (j < n2)
    {
        arr[k] = R[j];
        j++;
        k++;
    }
}

void mergeSortTask(int arr[], int left, int right)
{
    if (left < right)
    {
        int mid = left + (right - left) / 2;
#pragma omp task
        mergeSortTask(arr, left, mid);
#pragma omp task
        mergeSortTask(arr, mid + 1, right);
#pragma omp taskwait
        merge(arr, left, mid, right);
    }
}

void mergeSort(int arr[], int left, int right)
{
#pragma omp parallel num_threads(4)
    {
#pragma omp single
        {
            mergeSortTask(arr, left, right);
        }
    }
}

// Bubble Sort

void bubbleSort(int arr[], int n)
{
#pragma omp parallel num_threads(4)
    {
        for (int phase = 0; phase < n; phase++)
        {
            int start = phase % 2;

#pragma omp for
            for (int i = start; i < n - 1; i += 2)
            {
                if (arr[i] > arr[i + 1])
                {
                    int temp = arr[i];
                    arr[i] = arr[i + 1];
                    arr[i + 1] = temp;
                }
            }
        }
    }
}

void printArray(int arr[], int n)
{
    for (int i = 0; i < n; i++)
        printf("%d ", arr[i]);
    printf("\n");
}
