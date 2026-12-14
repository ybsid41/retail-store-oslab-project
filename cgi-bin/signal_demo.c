
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

volatile sig_atomic_t shutdown_requested = 0;

void handle_signal(int signal_number)
{
    if (signal_number == SIGINT)
        shutdown_requested = 1;
    else if (signal_number == SIGTERM)
        shutdown_requested = 1;
}

int main(void)
{
    struct sigaction action;

    action.sa_handler = handle_signal;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;

    if (sigaction(SIGINT, &action, NULL) == -1)
    {
        perror("sigaction SIGINT");
        return 1;
    }

    if (sigaction(SIGTERM, &action, NULL) == -1)
    {
        perror("sigaction SIGTERM");
        return 1;
    }

    printf("Signal Handling Demo Started\n");
    printf("PID: %ld\n", (long)getpid());
    printf("Press Ctrl+C to request shutdown.\n\n");

    while (!shutdown_requested)
    {
        printf("Program is running...\n");
        sleep(2);
    }

    printf("\nShutdown signal received.\n");
    printf("Performing graceful cleanup...\n");

    printf("Program terminated safely.\n");

    return 0;
}
