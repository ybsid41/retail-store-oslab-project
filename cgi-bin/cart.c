
#include <stdio.h>
#include <stdlib.h>
#include <mysql/mysql.h>
#include "db_config.h"

int main(void) {
    printf("Content-Type: application/json\r\n\r\n");

    MYSQL *conn = mysql_init(NULL);

    if (!conn || !mysql_real_connect(conn, DB_HOST, DB_USER,
                                     DB_PASS, DB_NAME, 0, NULL, 0)) {
        printf("{\"success\":false,\"error\":\"Database connection failed\"}");
        if (conn) mysql_close(conn);
        return 0;
    }

    const char *query =
        "SELECT p.id, p.name, p.price, c.quantity, "
        "(p.price * c.quantity) AS subtotal "
        "FROM cart_items c "
        "JOIN products p ON c.product_id = p.id";

    if (mysql_query(conn, query)) {
        printf("{\"success\":false,\"error\":\"Query failed\"}");
        mysql_close(conn);
        return 0;
    }

    MYSQL_RES *result = mysql_store_result(conn);

    if (!result) {
        printf("{\"success\":false,\"error\":\"Could not retrieve cart\"}");
        mysql_close(conn);
        return 0;
    }

    MYSQL_ROW row;
    double total = 0.0;
    int first = 1;

    printf("{\"success\":true,\"items\":[");

    while ((row = mysql_fetch_row(result))) {
        if (!first) printf(",");
        first = 0;

        double subtotal = atof(row[4]);
        total += subtotal;

        printf("{\"id\":%s,\"name\":\"%s\","
               "\"price\":%s,\"quantity\":%s,"
               "\"subtotal\":%.2f}",
               row[0], row[1], row[2], row[3], subtotal);
    }

    printf("],\"total\":%.2f}", total);

    mysql_free_result(result);
    mysql_close(conn);

    return 0;
}
