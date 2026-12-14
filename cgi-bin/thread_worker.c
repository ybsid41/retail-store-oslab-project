
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define NUM_THREADS 3

void *thread_function(void *arg)
{
    int thread_number = *(int *)arg;

    printf("Thread %d started.\n", thread_number);
    printf("Thread %d ID: %lu\n",
           thread_number, (unsigned long)pthread_self());

    // Simulate some work.
    sleep(2);

    printf("Thread %d completed.\n", thread_number);

    return NULL;
}

int main(void)
{
    pthread_t threads[NUM_THREADS];
    int thread_numbers[NUM_THREADS];

    printf("Multithreaded Order Processing Started\n");
    printf("Main Thread ID: %lu\n\n",
           (unsigned long)pthread_self());

    // Create three threads.
    for (int i = 0; i < NUM_THREADS; i++)
    {
        thread_numbers[i] = i + 1;

        int result = pthread_create(
            &threads[i],
            NULL,
            thread_function,
            &thread_numbers[i]
        );

        if (result != 0)
        {
            fprintf(stderr, "Failed to create thread %d\n", i + 1);
            return 1;
        }
    }

    // Wait for all threads to finish.
    for (int i = 0; i < NUM_THREADS; i++)
    {
        pthread_join(threads[i], NULL);
    }

    printf("\nAll threads completed successfully.\n");

    return 0;
}
