#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#define CL_TARGET_OPENCL_VERSION 120
#include <CL/cl.h>

#define BLOCK_SIZE 16

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

const char *kernelSource =
"__kernel void sobel_kernel(                              \n"
"    __global const unsigned char *input,                 \n"
"    __global unsigned char *output,                      \n"
"    int width, int height)                               \n"
"{                                                       \n"
"    int j = get_global_id(0);                            \n"
"    int i = get_global_id(1);                            \n"
"                                                        \n"
"    if (i >= height || j >= width) return;               \n"
"                                                        \n"
"    int channels = 3;                                    \n"
"    int k_offset = 1;                                    \n"
"                                                        \n"
"    int Gx[3][3] = {                                     \n"
"        {-1, 0, 1},                                      \n"
"        {-2, 0, 2},                                      \n"
"        {-1, 0, 1}                                       \n"
"    };                                                  \n"
"                                                        \n"
"    int Gy[3][3] = {                                     \n"
"        {-1, -2, -1},                                    \n"
"        { 0,  0,  0},                                    \n"
"        { 1,  2,  1}                                     \n"
"    };                                                  \n"
"                                                        \n"
"    if (i == 0 || i == height - 1 ||                     \n"
"        j == 0 || j == width - 1) {                      \n"
"        for (int c = 0; c < channels; c++)               \n"
"            output[(i * width + j) * channels + c] = 0;  \n"
"        return;                                         \n"
"    }                                                   \n"
"                                                        \n"
"    for (int c = 0; c < channels; c++) {                 \n"
"        float sum_x = 0.0f;                              \n"
"        float sum_y = 0.0f;                              \n"
"                                                        \n"
"        for (int ki = 0; ki < 3; ki++) {                  \n"
"            for (int kj = 0; kj < 3; kj++) {              \n"
"                int pixel_row = i + ki - k_offset;      \n"
"                int pixel_col = j + kj - k_offset;      \n"
"                                                        \n"
"                int pixel_idx =                         \n"
"                    (pixel_row * width + pixel_col)     \n"
"                    * channels + c;                     \n"
"                                                        \n"
"                unsigned char pixel_val = input[pixel_idx];\n"
"                                                        \n"
"                sum_x += (float)pixel_val * Gx[ki][kj];  \n"
"                sum_y += (float)pixel_val * Gy[ki][kj];  \n"
"            }                                           \n"
"        }                                               \n"
"                                                        \n"
"        float magnitude =                                \n"
"            sqrt(sum_x * sum_x + sum_y * sum_y);          \n"
"                                                        \n"
"        magnitude *= 2.0f;                               \n"
"                                                        \n"
"        if (magnitude > 255.0f) magnitude = 255.0f;       \n"
"        if (magnitude < 0.0f) magnitude = 0.0f;           \n"
"                                                        \n"
"        int out_idx = (i * width + j) * channels + c;    \n"
"        output[out_idx] = (unsigned char)magnitude;     \n"
"    }                                                   \n"
"}                                                       \n";
void convolve_sobel_color(
    unsigned char *input,
    unsigned char *output,
    int width,
    int height)
{
    size_t image_bytes = (size_t)width * height * 3;
    cl_platform_id platform;
    cl_device_id device;
    cl_context context;
    cl_command_queue command_queue;
    cl_mem bufferInput, bufferOutput;
    cl_program program;
    cl_kernel kernel;
    cl_int ret;
    clGetPlatformIDs(1, &platform, NULL);
    ret = clGetDeviceIDs(
        platform, CL_DEVICE_TYPE_GPU,
        1, &device, NULL
    );
    if (ret != CL_SUCCESS) {
        fprintf(stderr, "OpenCL GPU not found\n");
        exit(EXIT_FAILURE);
    }
    context = clCreateContext(
        NULL, 1, &device, NULL, NULL, &ret
    );
    command_queue = clCreateCommandQueue(
        context, device, CL_QUEUE_PROFILING_ENABLE, &ret
    );
    bufferInput = clCreateBuffer(
        context, CL_MEM_READ_ONLY,
        image_bytes, NULL, &ret
    );
    bufferOutput = clCreateBuffer(
        context, CL_MEM_WRITE_ONLY,
        image_bytes, NULL, &ret
    );
    clEnqueueWriteBuffer(
        command_queue, bufferInput, CL_TRUE,
        0, image_bytes, input, 0, NULL, NULL
    );
    program = clCreateProgramWithSource(
        context, 1, &kernelSource, NULL, &ret
    );
    ret = clBuildProgram(
        program, 1, &device, NULL, NULL, NULL
    );
    if (ret != CL_SUCCESS) {
        char log[4096];
        clGetProgramBuildInfo(
            program, device, CL_PROGRAM_BUILD_LOG,
            sizeof(log), log, NULL
        );
        fprintf(stderr, "%s\n", log);
        exit(EXIT_FAILURE);
    }
    kernel = clCreateKernel(
        program, "sobel_kernel", &ret
    );
    clSetKernelArg(kernel, 0, sizeof(cl_mem), &bufferInput);
    clSetKernelArg(kernel, 1, sizeof(cl_mem), &bufferOutput);
    clSetKernelArg(kernel, 2, sizeof(int), &width);
    clSetKernelArg(kernel, 3, sizeof(int), &height);
    size_t local_work_size[2] = {
        BLOCK_SIZE, BLOCK_SIZE
    };
    size_t global_work_size[2] = {
        ((width + BLOCK_SIZE - 1) / BLOCK_SIZE) * BLOCK_SIZE,
        ((height + BLOCK_SIZE - 1) / BLOCK_SIZE) * BLOCK_SIZE
    };
    clEnqueueNDRangeKernel(
        command_queue,
        kernel,
        2,
        NULL,
        global_work_size,
        local_work_size,
        0, NULL, NULL
    );
    clFinish(command_queue);
    clEnqueueReadBuffer(
        command_queue, bufferOutput, CL_TRUE,
        0, image_bytes, output, 0, NULL, NULL
    );
    clReleaseMemObject(bufferInput);
    clReleaseMemObject(bufferOutput);
    clReleaseKernel(kernel);
    clReleaseProgram(program);
    clReleaseCommandQueue(command_queue);
    clReleaseContext(context);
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
    printf("Time taken OpenCL: %.6f seconds\n", elapsed_time);

    // Save output
    char *output_path = "output_sobel_opencl.bmp";
    stbi_write_bmp(output_path, width, height, 3, output_image);
    printf("Saved edge visual to '%s'\n", output_path);

    stbi_image_free(input_image);
    free(output_image);

    return 0;
}
