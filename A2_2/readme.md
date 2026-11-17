# Assignment 2, part 2 - Multithreading
## Files
- sumT.c: parallel array sum
- matrixT.h: header file for matrix multiplication program. Contains thread and helper functions
- matrixT.c: main program for matrix multiplication


## Changing the number of threads
Edit the NUM_THREADS value at the top of the sumT.c and matrixT.h files, then recompile.

## Compilation
gcc -pthread sumT.c -o sumT.out
gcc -pthread matrixT.c -o matrixT.out

# Run
./sumT
./matrixT

