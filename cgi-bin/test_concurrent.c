
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include "logger.h"

#define NUM_PROCESSES 5
#define ENTRIES_PER_PROCESS 20

int main(void)
{
    for (int i = 0; i < NUM_PROCESSES; i++) {
        pid_t pid = fork();

        if (pid < 0) {
            perror("fork failed");
            return 1;
        }

        if (pid == 0) {
            // Child process
            char message[100];

            for (int j = 0; j < ENTRIES_PER_PROCESS; j++) {
                snprintf(message, sizeof(message),
                         "Child %d (PID %ld): Log entry %d",
                         i + 1, (long)getpid(), j + 1);

                log_event(message);
            }

            return 0;
        }
    }

    // Parent waits for all child processes.
    for (int i = 0; i < NUM_PROCESSES; i++) {
        wait(NULL);
    }

    printf("All child processes completed.\n");
    return 0;
}
