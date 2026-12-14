
#include <stdio.h>
#include <pthread.h>

#define NUM_THREADS 3
#define ITERATIONS 100000

int counter = 0;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

void *increment_counter(void *arg)
{
    int thread_number = *(int *)arg;

    for (int i = 0; i < ITERATIONS; i++)
    {
        pthread_mutex_lock(&mutex);

        // Critical section
        counter++;

        pthread_mutex_unlock(&mutex);
    }

    printf("Thread %d completed.\n", thread_number);

    return NULL;
}

int main(void)
{
    pthread_t threads[NUM_THREADS];
    int thread_numbers[NUM_THREADS];

    printf("Starting with mutex...\n");

    for (int i = 0; i < NUM_THREADS; i++)
    {
        thread_numbers[i] = i + 1;

        int result = pthread_create(
            &threads[i], NULL,
            increment_counter, &thread_numbers[i]
        );

        if (result != 0)
        {
            fprintf(stderr, "Thread creation failed.\n");
            return 1;
        }
    }

    for (int i = 0; i < NUM_THREADS; i++)
    {
        pthread_join(threads[i], NULL);
    }

    printf("\nExpected counter value: %d\n",
           NUM_THREADS * ITERATIONS);

    printf("Actual counter value: %d\n", counter);

    pthread_mutex_destroy(&mutex);

    return 0;
}
