
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <mysql/mysql.h>
#include <unistd.h>
#include <signal.h>

#include "db_config.h"

#define NUM_THREADS 3

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

int completed_orders = 0;
volatile sig_atomic_t shutdown_requested = 0;

/* Signal handler: only sets a flag. */
void handle_signal(int signal_number)
{
    (void)signal_number;
    shutdown_requested = 1;
}

MYSQL *connect_db(void)
{
    MYSQL *conn = mysql_init(NULL);

    if (conn == NULL)
        return NULL;

    if (mysql_real_connect(conn, DB_HOST, DB_USER, DB_PASS,
                           DB_NAME, 0, NULL, 0) == NULL)
    {
        fprintf(stderr, "MySQL connection failed: %s\n",
                mysql_error(conn));
        mysql_close(conn);
        return NULL;
    }

    return conn;
}

int claim_order(MYSQL *conn)
{
    if (mysql_query(conn, "START TRANSACTION"))
        return -1;

    if (mysql_query(conn,
        "SELECT id FROM orders "
        "WHERE status = 'PLACED' "
        "ORDER BY id LIMIT 1 FOR UPDATE SKIP LOCKED"))
    {
        mysql_query(conn, "ROLLBACK");
        return -1;
    }

    MYSQL_RES *result = mysql_store_result(conn);

    if (result == NULL)
    {
        mysql_query(conn, "ROLLBACK");
        return -1;
    }

    MYSQL_ROW row = mysql_fetch_row(result);

    if (row == NULL)
    {
        mysql_free_result(result);
        mysql_query(conn, "COMMIT");
        return 0;
    }

    int order_id = atoi(row[0]);
    mysql_free_result(result);

    char query[128];

    snprintf(query, sizeof(query),
             "UPDATE orders SET status = 'PROCESSING' "
             "WHERE id = %d", order_id);

    if (mysql_query(conn, query))
    {
        mysql_query(conn, "ROLLBACK");
        return -1;
    }

    if (mysql_query(conn, "COMMIT"))
    {
        mysql_query(conn, "ROLLBACK");
        return -1;
    }

    return order_id;
}

void *process_orders(void *arg)
{
    int thread_id = *(int *)arg;

    if (mysql_thread_init() != 0)
    {
        fprintf(stderr, "Thread %d: MySQL thread initialization failed.\n",
                thread_id);
        return NULL;
    }

    MYSQL *conn = connect_db();

    if (conn == NULL)
    {
        mysql_thread_end();
        return NULL;
    }

    if (conn == NULL)
        return NULL;

    printf("Thread %d started.\n", thread_id);

    while (!shutdown_requested)
    {
        int order_id = claim_order(conn);

        if (order_id == 0)
        {
            printf("Thread %d: No pending orders.\n", thread_id);
            break;
        }

        if (order_id < 0)
        {
            fprintf(stderr, "Thread %d: Failed to claim order.\n",
                    thread_id);
            break;
        }

        printf("Thread %d: Processing order %d...\n",
               thread_id, order_id);

        // Finish the current order even if shutdown is requested.
        sleep(2);

        char query[128];

        snprintf(query, sizeof(query),
                 "UPDATE orders SET status = 'COMPLETED' "
                 "WHERE id = %d AND status = 'PROCESSING'",
                 order_id);

        if (mysql_query(conn, query))
        {
            fprintf(stderr, "Thread %d: Update failed: %s\n",
                    thread_id, mysql_error(conn));
            break;
        }

        pthread_mutex_lock(&mutex);
        completed_orders++;
        pthread_mutex_unlock(&mutex);

        printf("Thread %d: Order %d completed.\n",
               thread_id, order_id);
    }

    mysql_close(conn);
    mysql_thread_end();

    printf("Thread %d exiting.\n", thread_id);

    return NULL;
}

int main(void)
{
    if (mysql_library_init(0, NULL, NULL) != 0)
    {
        fprintf(stderr, "MySQL library initialization failed.\n");
        return 1;
    }
    struct sigaction action;

    action.sa_handler = handle_signal;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;

    sigaction(SIGINT, &action, NULL);
    sigaction(SIGTERM, &action, NULL);

    pthread_t threads[NUM_THREADS];
    int thread_ids[NUM_THREADS];

    printf("Order Processing System Started\n");
    printf("PID: %ld\n", (long)getpid());

    for (int i = 0; i < NUM_THREADS; i++)
    {
        thread_ids[i] = i + 1;

        int result = pthread_create(
            &threads[i], NULL,
            process_orders, &thread_ids[i]
        );

        if (result != 0)
        {
            fprintf(stderr, "Failed to create thread %d\n", i + 1);
            shutdown_requested = 1;

            // Wait for threads already created.
            for (int j = 0; j < i; j++)
                pthread_join(threads[j], NULL);

            pthread_mutex_destroy(&mutex);
            mysql_library_end();
            return 1;
        }
    }

    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);

    printf("\nShutdown/processing complete.\n");
    printf("Orders completed in this run: %d\n", completed_orders);

    pthread_mutex_destroy(&mutex);
    mysql_library_end();
    return 0;
}
