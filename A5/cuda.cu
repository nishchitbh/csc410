#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <cuda_runtime.h>

#define BLOCK_SIZE 16

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

__global__ void sobel_kernel(
    const unsigned char *input,
    unsigned char *output,
    int width,
    int height)
{
    int j = blockIdx.x * blockDim.x + threadIdx.x;
    int i = blockIdx.y * blockDim.y + threadIdx.y;
    if (i >= height || j >= width)
        return;
    int channels = 3;
    int k_offset = 1;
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
    if (i == 0 || i == height - 1 ||
        j == 0 || j == width - 1) {
        for (int c = 0; c < channels; c++)
            output[(i * width + j) * channels + c] = 0;
        return;
    }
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

void convolve_sobel_color(
    unsigned char *input,
    unsigned char *output,
    int width,
    int height)
{
    size_t image_bytes = (size_t)width * height * 3;
    unsigned char *d_input;
    unsigned char *d_output;
    cudaMalloc(&d_input, image_bytes);
    cudaMalloc(&d_output, image_bytes);
    cudaMemcpy(
        d_input,
        input,
        image_bytes,
        cudaMemcpyHostToDevice
    );
    dim3 threadsPerBlock(BLOCK_SIZE, BLOCK_SIZE);
    dim3 blocksPerGrid(
        (width + BLOCK_SIZE - 1) / BLOCK_SIZE,
        (height + BLOCK_SIZE - 1) / BLOCK_SIZE
    );
    sobel_kernel<<<blocksPerGrid, threadsPerBlock>>>(
        d_input,
        d_output,
        width,
        height
    );
    cudaDeviceSynchronize();
    cudaMemcpy(
        output,
        d_output,
        image_bytes,
        cudaMemcpyDeviceToHost
    );
    cudaFree(d_input);
    cudaFree(d_output);
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input_image_path>\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *input_path = argv[1];
    int width, height, actual_channels;

    printf("Loading color image: %s...\n", input_path);
    // Request 3 channels (RGB) explicitly
    unsigned char *input_image = stbi_load(input_path, &width, &height, &actual_channels, 3);

    if (!input_image)
    {
        fprintf(stderr, "Error: Could not load image file.\n");
        return EXIT_FAILURE;
    }


    // Allocate the output image memory buffer (Width * Height * 3 bytes)
    unsigned char *output_image = (unsigned char*)calloc(width * height * 3, sizeof(unsigned char));

    printf("Running Sobel operator...\n");
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    convolve_sobel_color(input_image, output_image, width, height);

    clock_gettime(CLOCK_MONOTONIC, &end);
    double elapsed_time = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("Time taken cuda: %.6f seconds\n", elapsed_time);

    // Save output
    char *output_path = "output_sobel_.bmp";
    stbi_write_bmp(output_path, width, height, 3, output_image);
    printf("Saved edge visual to '%s'\n", output_path);

    stbi_image_free(input_image);
    free(output_image);

    return 0;
}
