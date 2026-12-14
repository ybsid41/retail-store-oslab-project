
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mysql/mysql.h>
#include "db_config.h"
#include <errno.h>

/* Print a string safely as a JSON string. */
void print_json_string(const char *str) {
    putchar('"');

    if (str != NULL) {
        while (*str) {
            unsigned char c = (unsigned char)*str++;

            switch (c) {
                case '"':  printf("\\\""); break;
                case '\\': printf("\\\\"); break;
                case '\n': printf("\\n"); break;
                case '\r': printf("\\r"); break;
                case '\t': printf("\\t"); break;
                default:
                    if (c < 32)
                        printf("\\u%04x", c);
                    else
                        putchar(c);
            }
        }
    }

    putchar('"');
}

int main(void) {
    printf("Content-Type: application/json\r\n\r\n");

    MYSQL *conn = mysql_init(NULL);

    if (!conn || !mysql_real_connect(
            conn, DB_HOST, DB_USER, DB_PASS, DB_NAME, 0, NULL, 0)) {
        printf("{\"success\":false,\"error\":\"Database connection failed\"}");
        if (conn) mysql_close(conn);
        return 0;
    }

    const char *query =
        "SELECT o.id, o.total_amount, o.status, o.created_at, "
        "oi.product_name, oi.price, oi.quantity "
        "FROM orders o "
        "LEFT JOIN order_items oi ON o.id = oi.order_id "
        "ORDER BY o.id DESC, oi.id ASC";

    if (mysql_query(conn, query)) {
        printf("{\"success\":false,\"error\":\"Could not retrieve orders\"}");
        mysql_close(conn);
        return 0;
    }

    MYSQL_RES *result = mysql_store_result(conn);

    if (!result) {
        printf("{\"success\":false,\"error\":\"Could not read order data\"}");
        mysql_close(conn);
        return 0;
    }

    MYSQL_ROW row;
    long long previous_id = -1;
    int first_order = 1;
    int first_item = 1;

    printf("{\"success\":true,\"orders\":[");

    while ((row = mysql_fetch_row(result))) {
        char *endptr;
        errno = 0;

        long long current_id = strtoll(row[0], &endptr, 10);

        if (errno != 0 || endptr == row[0] ||
            *endptr != '\0' || current_id <= 0) {
            mysql_free_result(result);
            mysql_close(conn);
            return 1;
        }

        if (current_id != previous_id) {
            if (!first_order) {
                printf("]}");
                printf(",");
            }

            first_order = 0;
            first_item = 1;
            previous_id = current_id;

            printf("{\"id\":%s,\"total\":%s,\"status\":",
                   row[0], row[1]);

            print_json_string(row[2]);

            printf(",\"date\":");
            print_json_string(row[3]);

            printf(",\"items\":[");
        }

        /* LEFT JOIN may return NULL when an order has no items. */
        if (row[4] != NULL) {
            if (!first_item)
                printf(",");

            first_item = 0;

            printf("{\"name\":");
            print_json_string(row[4]);

            printf(",\"price\":%s,\"quantity\":%s}",
                   row[5], row[6]);
        }
    }

    if (!first_order)
        printf("]}");

    printf("]}");

    mysql_free_result(result);
    mysql_close(conn);

    return 0;
}
