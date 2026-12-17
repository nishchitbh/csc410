
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <pthread.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

const int Gx[3][3] = {
    {-1, 0, 1},
    {-2, 0, 2},
    {-1, 0, 1}
};

const int Gy[3][3] = {
    {-1, -2, -1},
    { 0,  0,  0},
    { 1,  2,  1}
};

typedef struct {
    const unsigned char *input;
    unsigned char *output;
    int width, height;
    int start_row, end_row;
} Args;

void convolve_sobel_color(
    const unsigned char *input,
    unsigned char *output,
    int width,
    int height,
    int start_row,
    int end_row)
{
    int channels = 3;
    int k_offset = 1;

    for (int i = start_row; i < end_row; i++) {
        for (int j = k_offset; j < width - k_offset; j++) {
            for (int c = 0; c < channels; c++) {

                float sum_x = 0.0f;
                float sum_y = 0.0f;

                for (int ki = 0; ki < 3; ki++) {
                    for (int kj = 0; kj < 3; kj++) {

                        int pixel_row = i + ki - k_offset;
                        int pixel_col = j + kj - k_offset;

                        int pixel_idx =
                            (pixel_row * width + pixel_col)
                            * channels + c;

                        unsigned char pixel_val = input[pixel_idx];

                        sum_x += (float)pixel_val * Gx[ki][kj];
                        sum_y += (float)pixel_val * Gy[ki][kj];
                    }
                }

                float magnitude =
                    sqrtf(sum_x * sum_x + sum_y * sum_y);

                magnitude *= 2.0f;

                if (magnitude > 255.0f)
                    magnitude = 255.0f;

                if (magnitude < 0.0f)
                    magnitude = 0.0f;

                int out_idx = (i * width + j) * channels + c;
                output[out_idx] = (unsigned char)magnitude;
            }
        }
    }
}

void *sobel_worker(void *arg)
{
    Args *task = (Args *)arg;

    convolve_sobel_color(
        task->input,
        task->output,
        task->width,
        task->height,
        task->start_row,
        task->end_row
    );

    return NULL;
}

int main(int argc, char *argv[])
{
    char *input_path = argv[1];
    int num_threads = argc >= 3 ? atoi(argv[2]) : 4;

    int width, height, actual_channels;

    printf("Loading color image: %s...\n", input_path);

    unsigned char *input_image =
        stbi_load(input_path, &width, &height, &actual_channels, 3);

    int image_bytes = width * height * 3;

    unsigned char *output_image = calloc(image_bytes, 1);

    int work_rows = height - 2;

    if (num_threads > work_rows)
        num_threads = work_rows;

    pthread_t *threads = malloc(num_threads * sizeof(*threads));
    Args *tasks = malloc(num_threads * sizeof(*tasks));

    int rows_per_thread = work_rows / num_threads;
    int remainder = work_rows % num_threads;
    int next_row = 1;

    for (int t = 0; t < num_threads; t++) {

        int rows = rows_per_thread + (t < remainder ? 1 : 0);

        tasks[t] = (Args){
            input_image,
            output_image,
            width,
            height,
            next_row,
            next_row + rows
        };

        next_row += rows;
    }

    printf("Running Sobel operator with %d pthreads...\n",num_threads);

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int t = 0; t < num_threads; t++) {
        pthread_create(
            &threads[t],
            NULL,
            sobel_worker,
            &tasks[t]
        );
    }

    for (int t = 0; t < num_threads; t++) {
        pthread_join(threads[t], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);

    double elapsed_time =
        (end.tv_sec - start.tv_sec) +
        (end.tv_nsec - start.tv_nsec) / 1e9;

    printf("Time taken with pthreads: %.6f seconds\n",elapsed_time);

    char *output_path = "output_sobel_pthreads.bmp";

    stbi_write_bmp(output_path, width, height, 3, output_image);

    printf("Saved edge visual to '%s'\n", output_path);

    free(threads);
    free(tasks);
    free(output_image);
    stbi_image_free(input_image);

    return 0;
}
