# CUDA
The CUDA code uses a 2-d grid of 16 x 16 thread blocks. Memory is explicitly allocated on the GPU and each thread independently applies the Sobel operator to its assigned pixel.

# OpenCL
It follows the same parallelization strategy as CUDA but uses OpenCL work-items and work-groups. The kernel is compiled at runtime.

Both implementations use host-device synchronization to ensure computation is complete before retrieving the results. I haven't use synchronization between individual GPU threads.
