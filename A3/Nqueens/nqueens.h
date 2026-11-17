#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>

bool isSafe(int board[], int row, int col, int n)
{
    for (int i = 0; i < col; i++)
    {
        if (board[i] == row || abs(board[i] - row) == abs(i - col))
        {
            return false;
        }
    }
    return true;
}

void solveNQueensUtil(int board[], int col, int n)
{
    if (col == n)
    {
#pragma omp critical
        {
            for (int i = 0; i < n; i++)
                printf("%d ", board[i]);

            printf("\n");
        }
        return;
    }

    if (col == 0)
    {
#pragma omp parallel for num_threads(4)
        for (int row = 0; row < n; row++)
        {
            int *localBoard = malloc(n * sizeof(int));
            if (localBoard == NULL)
                continue;

            for (int i = 0; i < n; i++)
                localBoard[i] = board[i];

            localBoard[col] = row;
            solveNQueensUtil(localBoard, col + 1, n);

            free(localBoard);
        }
    }
    else
    {
        for (int row = 0; row < n; row++)
        {
            if (isSafe(board, row, col, n))
            {
                board[col] = row;
                solveNQueensUtil(board, col + 1, n);
            }
        }
    }
}
