#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    int *numbers;
    int i;
    long long total_sum = 0;

    if (argc != 2) {
        printf("Usage: %s <N>\n", argv[0]);
        return 1;
    }

    int N = atoi(argv[1]);
    if (N <= 0) {
        fprintf(stderr, "N must be a positive integer.\n");
        return 1;
    }

    numbers = malloc((size_t)N * sizeof(int));
    if (numbers == NULL) {
        perror("malloc");
        return 1;
    }

    for (i = 0; i < N; i++) {
        numbers[i] = i + 1;
    }

    for (i = 0; i < N; i++) {
        total_sum += numbers[i];
    }

    printf("Total sum = %lld\n", total_sum);
    free(numbers);
    return 0;
}
