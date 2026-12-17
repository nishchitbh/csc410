#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <stdint.h>
#include <omp.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

int Gx[3][3] = {
    {-1, 0, 1},
    {-2, 0, 2},
    {-1, 0, 1}
};

int Gy[3][3] = {
    {-1, -2, -1},
    { 0,  0,  0},
    { 1,  2,  1}
};

void convolve_sobel_color(const unsigned char *input, unsigned char *output, int width, int height)
{
    const int k_offset = 1;
    const int channels = 3;

    #pragma omp parallel for collapse(2) schedule(static)
    for (int i = k_offset; i < height - k_offset; i++) {
        for (int j = k_offset; j < width - k_offset; j++) {
            for (int c = 0; c < channels; c++) {
                float sum_x = 0.0f;
                float sum_y = 0.0f;

                for (int ki = 0; ki < 3; ki++) {
                    for (int kj = 0; kj < 3; kj++) {
                        int pixel_row = i + (ki - k_offset);
                        int pixel_col = j + (kj - k_offset);
                        size_t pixel_idx = ((size_t)pixel_row * (size_t)width + (size_t)pixel_col) * channels + c;
                        unsigned char pixel_val = input[pixel_idx];

                        sum_x += (float)pixel_val * Gx[ki][kj];
                        sum_y += (float)pixel_val * Gy[ki][kj];
                    }
                }

                float magnitude = sqrtf(sum_x * sum_x + sum_y * sum_y);
                magnitude *= 2.0f;
                if (magnitude > 255.0f) magnitude = 255.0f;
                if (magnitude < 0.0f) magnitude = 0.0f;

                size_t out_idx = ((size_t)i * (size_t)width + (size_t)j) * channels + c;
                output[out_idx] = (unsigned char)magnitude;
            }
        }
    }
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input_image_path> [threads]\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (argc >= 3) {
        char *end = NULL;
        long parsed = strtol(argv[2], &end, 10);
        if (end == argv[2] || *end != '\0' || parsed < 1 || parsed > 256) {
            fprintf(stderr, "Thread count must be an integer from 1 to 256.\n");
            return EXIT_FAILURE;
        }
        omp_set_num_threads((int)parsed);
    }

    const char *input_path = argv[1];
    int width, height, actual_channels;
    printf("Loading color image: %s...\n", input_path);
    unsigned char *input_image = stbi_load(input_path, &width, &height, &actual_channels, 3);
    if (!input_image) {
        fprintf(stderr, "Error: Could not load image file.\n");
        return EXIT_FAILURE;
    }

    if (width <= 0 || height <= 0 || (size_t)width > SIZE_MAX / (size_t)height / 3) {
        fprintf(stderr, "Error: Unsupported image dimensions.\n");
        stbi_image_free(input_image);
        return EXIT_FAILURE;
    }
    size_t image_bytes = (size_t)width * (size_t)height * 3;
    unsigned char *output_image = calloc(image_bytes, 1);
    if (!output_image) {
        fprintf(stderr, "Error: Could not allocate output image.\n");
        stbi_image_free(input_image);
        return EXIT_FAILURE;
    }

    printf("Running Sobel operator with OpenMP (max threads: %d)...\n", omp_get_max_threads());
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    convolve_sobel_color(input_image, output_image, width, height);

    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed_time = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("Time taken with OpenMP: %.6f seconds\n", elapsed_time);

    const char *output_path = "output_sobel_openmp.bmp";
    if (!stbi_write_bmp(output_path, width, height, 3, output_image)) {
        fprintf(stderr, "Error: Could not save output image.\n");
        stbi_image_free(input_image);
        free(output_image);
        return EXIT_FAILURE;
    }
    printf("Saved edge visual to '%s'\n", output_path);

    stbi_image_free(input_image);
    free(output_image);
    return EXIT_SUCCESS;
}
