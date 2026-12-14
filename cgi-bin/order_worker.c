
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <mysql/mysql.h>

#include "db_config.h"

#define NUM_WORKERS 3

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

/* Claim one pending order safely. */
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
        return 0;  // No pending order.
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

/* Each child processes orders until none remain. */
void worker(int worker_id)
{
    MYSQL *conn = connect_db();

    if (conn == NULL)
        exit(1);

    printf("Worker %d started. PID: %ld\n",
           worker_id, (long)getpid());

    while (1)
    {
        int order_id = claim_order(conn);

        if (order_id == 0)
        {
            printf("Worker %d: No pending orders.\n", worker_id);
            break;
        }

        if (order_id < 0)
        {
            fprintf(stderr, "Worker %d: Failed to claim order.\n",
                    worker_id);
            mysql_close(conn);
            exit(1);
        }

        printf("Worker %d: Processing order %d...\n",
               worker_id, order_id);

        sleep(2);  // Simulate order processing.

        char query[128];

        snprintf(query, sizeof(query),
                 "UPDATE orders SET status = 'COMPLETED' "
                 "WHERE id = %d AND status = 'PROCESSING'",
                 order_id);

        if (mysql_query(conn, query))
        {
            fprintf(stderr, "Worker %d: Update failed: %s\n",
                    worker_id, mysql_error(conn));
            mysql_close(conn);
            exit(1);
        }

        printf("Worker %d: Order %d completed.\n",
               worker_id, order_id);
    }

    mysql_close(conn);
    exit(0);
}

int main(void)
{
    pid_t workers[NUM_WORKERS];

    printf("Order Processing System Started\n");
    printf("Parent PID: %ld\n\n", (long)getpid());

    for (int i = 0; i < NUM_WORKERS; i++)
    {
        pid_t pid = fork();

        if (pid < 0)
        {
            perror("fork failed");
            return 1;
        }

        if (pid == 0)
            worker(i + 1);

        workers[i] = pid;
    }

    for (int i = 0; i < NUM_WORKERS; i++)
    {
        int status;
        pid_t completed = waitpid(workers[i], &status, 0);

        if (completed > 0)
        {
            if (WIFEXITED(status))
                printf("Parent: Worker %ld exited with status %d\n",
                       (long)completed, WEXITSTATUS(status));
            else
                printf("Parent: Worker %ld terminated abnormally.\n",
                       (long)completed);
        }
    }

    printf("\nAll workers have exited.\n");
    return 0;
}
