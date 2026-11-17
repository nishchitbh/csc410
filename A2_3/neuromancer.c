// A NEUROMANCER CYBER HEIST - help needed with synchronization
// Task: Make this a fair game where the players take turns

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define NUM_PLAYERS 3
#define GAME_DURATION 10

int currentPlayer = 0;         // Index of the current player
int gameActive = 1;            // Game state
int scores[NUM_PLAYERS] = {0}; // Keep track of each player's score
pthread_mutex_t lock;

void *hack(void *arg)
{
    int id = *(int *)arg;

    while (gameActive)
    {

        pthread_mutex_lock(&lock);
        if (currentPlayer == id && gameActive)
        {
            printf("Player %d is attempting to hack... -------------- Current Player (%d)\n",
                   id + 1, currentPlayer + 1);
            sleep(1);
            // Randomly determine success or failure
            int hackResult = rand() % 10 + 1;
            if (hackResult <= 6)
            {
                printf("Player %d succeeded in hacking!\n", id + 1);
                scores[id]++;
            }
            else
            {
                printf("Player %d failed to hack!\n", id + 1);
            }

            // Move to the next player
            currentPlayer = (currentPlayer + 1) % NUM_PLAYERS;
        }

        pthread_mutex_unlock(&lock);
        sleep(1);
    }

    return NULL;
}

int main()
{
    pthread_t players[NUM_PLAYERS];
    pthread_mutex_init(&lock, NULL);
    int playerIds[NUM_PLAYERS];
    int winner = 0;

    srand(time(NULL));

    // Start player threads
    for (int i = 0; i < NUM_PLAYERS; i++)
    {
        playerIds[i] = i;
        pthread_create(&players[i], NULL, hack, &playerIds[i]);
    }

    // Let the game run for a specified duration
    sleep(GAME_DURATION);
    pthread_mutex_lock(&lock);
    gameActive = 0; // End the game
    pthread_mutex_unlock(&lock);

    // Join player threads
    for (int i = 0; i < NUM_PLAYERS; ++i)
    {
        pthread_join(players[i], NULL);
    }

    printf("--------- GAME OVER! ---------\n\n");

    int maxScore = scores[0];
    for (int i = 0; i < NUM_PLAYERS; i++)
    {
        if (scores[i] > maxScore)
        {
            maxScore = scores[i];
            winner = i;
        }
    }
    printf("Player %d wins with %d points\n", winner + 1, scores[winner]);
    pthread_mutex_destroy(&lock);

    return 0;
}
