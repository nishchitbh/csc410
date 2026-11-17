# Coding task 1, using pthreads
To parallelize the sequential version of the sobel edge detection algorithm, I divided the image's rows into multiple threads such that each thread process the assigned rows independently. If there are remaining rows resulting due to the remainder, the implementation assigns the remaining rows to the threads starting from the first thread again (if there are 8 threads and 18 rows, first two threads get 3 rows and the remianing threads get 2 rows.) Then, each thread applies the kernel on each row. I didn't use any locks because the threads write the corresponding rows in the output variable, so a data race doesn't occur.

# Coding task 1, using openmp
This is basically adding the line `#pragma omp parallel for collapse(2) schedule(static)` to the sequential code. `schedule(static)` divides the rows into the threads ahead of time.

