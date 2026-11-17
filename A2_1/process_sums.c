#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#define NUM_PROCESSES 1

int main(int argc, char *argv[]) {
    int number_of_values;
    int *numbers;
    int pipes[NUM_PROCESSES][2];
    pid_t child_pid;
    int process_number;
    int i;
    long long total_sum = 0;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <N>\n", argv[0]);
        return 1;
    }

    number_of_values = atoi(argv[1]);
    if (number_of_values <= 0) {
        fprintf(stderr, "N must be a positive integer.\n");
        return 1;
    }

    numbers = malloc((size_t)number_of_values * sizeof(int));
    if (numbers == NULL) {
        perror("malloc");
        return 1;
    }

    for (i = 0; i < number_of_values; i++) {
        numbers[i] = i + 1;
    }

    for (process_number = 0; process_number < NUM_PROCESSES; process_number++) {
        if (pipe(pipes[process_number]) == -1) {
            perror("pipe");
            free(numbers);
            return 1;
        }
    }

    for (process_number = 0; process_number < NUM_PROCESSES; process_number++) {
        child_pid = fork();

        if (child_pid < 0) {
            perror("fork");
            for (i = 0; i < NUM_PROCESSES; i++) {
                close(pipes[i][0]);
                close(pipes[i][1]);
            }
            while (wait(NULL) > 0) {
            }
            free(numbers);
            return 1;
        }

        if (child_pid == 0) {
            int start_index =
                process_number * number_of_values / NUM_PROCESSES;
            int end_index =
                (process_number + 1) * number_of_values / NUM_PROCESSES;
            long long partial_sum = 0;
            for (i = 0; i < NUM_PROCESSES; i++) {
                close(pipes[i][0]);
                if (i != process_number) {
                    close(pipes[i][1]);
                }
            }

            for (i = start_index; i < end_index; i++) {
                partial_sum += numbers[i];
            }

            if (write(pipes[process_number][1],
                      &partial_sum, sizeof(partial_sum)) == -1) {
                perror("write");
                close(pipes[process_number][1]);
                free(numbers);
                _exit(1);
            }

            close(pipes[process_number][1]);
            free(numbers);
            _exit(0);
        }
    }
    for (process_number = 0; process_number < NUM_PROCESSES; process_number++) {
        close(pipes[process_number][1]);
    }
    for (process_number = 0; process_number < NUM_PROCESSES; process_number++) {
        long long partial_sum = 0;
        ssize_t bytes_read = read(pipes[process_number][0],
                                  &partial_sum, sizeof(partial_sum));

        if (bytes_read != (ssize_t)sizeof(partial_sum)) {
            fprintf(stderr, "Could not read a complete partial sum.\n");
            close(pipes[process_number][0]);
            free(numbers);
            while (wait(NULL) > 0) {
            }
            return 1;
        }

        total_sum += partial_sum;
        close(pipes[process_number][0]);
    }
    for (process_number = 0; process_number < NUM_PROCESSES; process_number++) {
        wait(NULL);
    }

    printf("Total sum = %lld\n", total_sum);

    free(numbers);
    return 0;
}
