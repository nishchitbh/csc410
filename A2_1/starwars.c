#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

// Starting shield power level
int shield_power = 50;

int main(void) {
    pid_t child_pid;
    int character_number;

    printf("Millennium Falcon: Initial shield power level: %d%%\n\n",
           shield_power);
    for (character_number = 0; character_number < 4; character_number++) {
        child_pid = fork();

        if (child_pid < 0) {
            printf("fork creation failure\n");
            while (wait(NULL) > 0) {
            }
            return 1;
        }

        if (child_pid == 0) {
            int increase = 0;
            const char *character_name = "";

            if (character_number == 0) {
                character_name = "Luke";
                increase = 25;
            } else if (character_number == 1) {
                character_name = "Han";
                increase = 20;
            } else if (character_number == 2) {
                character_name = "Chewbacca";
                increase = 30;
            } else {
                character_name = "Leia";
                increase = 15;
            }

            printf("%s: Adjusting shields...\n", character_name);
            shield_power += increase;
            printf("%s: Shield power level now at %d%%\n\n",
                   character_name, shield_power);
            _exit(0);
        }
    }

    for (character_number = 0; character_number < 4; character_number++) {
        wait(NULL);
    }

    printf("Millennium Falcon: Final shield power level: %d%%\n",
           shield_power);
    printf("\nMay the forks be with you!\n");
    return 0;
}
