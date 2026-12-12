# MPI
## Overview
In this assignment, I used MPI to parallelize matrix multiplication, finding prime numbers using the Sieve of Eratosthenes, and calculating pi with trapezoilda rule.
## Matrix Multiplication
For this, I divided the rows of matrix A among the processes using MPI_Scatter() and broadcasted matrix B to all processes using MPI_Bcast(). Each process calculated its assigned portion of matrix C, and I used MPI_gather() to collect the results. Remaining rows (while using 6 processes) were calculated by rank 0.
## Sieve of Eratosthenes
I divided the range of number among the processes. Rank 0 first calculated the prime numbers upto the square root and broadcasted them to all processes. Then, each process eliminated multiples of those primes within its assigned range. Then, I used mpi gather to collect the results on rank 0.
## Trapezoildal Rule
I divided the iterations among the processes based on their rank. Each process calculates its local sum and I used mpi reduce to ad all the local sums. Rank 0 calculated the final value.
## Timing
Timing are documented in A4 (1).pdf
