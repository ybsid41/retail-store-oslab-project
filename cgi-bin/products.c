
#include <stdio.h>
#include <stdlib.h>
#include <mysql/mysql.h>

#include "db_config.h"

/* Print a string safely in JSON format. */
void print_json_string(const char *str)
{
    putchar('"');

    if (str != NULL)
    {
        for (int i = 0; str[i] != '\0'; i++)
        {
            unsigned char c = (unsigned char)str[i];

            switch (c)
            {
                case '"':  printf("\\\""); break;
                case '\\': printf("\\\\"); break;
                case '\b': printf("\\b"); break;
                case '\f': printf("\\f"); break;
                case '\n': printf("\\n"); break;
                case '\r': printf("\\r"); break;
                case '\t': printf("\\t"); break;

                default:
                    if (c < 0x20)
                        printf("\\u%04x", c);
                    else
                        putchar(c);
            }
        }
    }

    putchar('"');
}

int main(void)
{
    MYSQL *conn;
    MYSQL_RES *result;
    MYSQL_ROW row;

    printf("Content-Type: application/json\r\n\r\n");

    conn = mysql_init(NULL);

    if (conn == NULL)
    {
        printf("{\"error\":\"Database initialization failed\"}");
        return 1;
    }

    if (mysql_real_connect(conn, DB_HOST, DB_USER, DB_PASS,
                           DB_NAME, 0, NULL, 0) == NULL)
    {
        fprintf(stderr, "MySQL connection error: %s\n",
                mysql_error(conn));

        printf("{\"error\":\"Database connection failed\"}");
        mysql_close(conn);
        return 1;
    }

    if (mysql_query(conn,
        "SELECT id, name, price, stock FROM products"))
    {
        fprintf(stderr, "MySQL query error: %s\n",
                mysql_error(conn));

        printf("{\"error\":\"Product query failed\"}");
        mysql_close(conn);
        return 1;
    }

    result = mysql_store_result(conn);

    if (result == NULL)
    {
        printf("{\"error\":\"Could not retrieve products\"}");
        mysql_close(conn);
        return 1;
    }

    printf("{\"products\":[");

    int first = 1;

    while ((row = mysql_fetch_row(result)) != NULL)
    {
        if (!first)
            printf(",");

        first = 0;

        printf("{\"id\":%s,\"name\":", row[0]);

        print_json_string(row[1]);

        printf(",\"price\":%s,\"stock\":%s}",
               row[2], row[3]);
    }

    printf("]}");

    mysql_free_result(result);
    mysql_close(conn);

    return 0;
}
