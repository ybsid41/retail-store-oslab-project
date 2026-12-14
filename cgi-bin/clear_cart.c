
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mysql/mysql.h>
#include "db_config.h"
#include "logger.h"

int main(void) {
    printf("Content-Type: application/json\r\n\r\n");

    const char *method = getenv("REQUEST_METHOD");

    if (!method || strcmp(method, "POST") != 0) {
        printf("{\"success\":false,\"error\":\"POST required\"}");
        return 0;
    }

    MYSQL *conn = mysql_init(NULL);

    if (!conn || !mysql_real_connect(conn, DB_HOST, DB_USER,
                                     DB_PASS, DB_NAME, 0, NULL, 0)) {
        printf("{\"success\":false,\"error\":\"Database connection failed\"}");
        if (conn) mysql_close(conn);
        return 0;
    }

    if (mysql_query(conn, "DELETE FROM cart_items") != 0) {
        printf("{\"success\":false,\"error\":\"Could not clear cart\"}");
        mysql_close(conn);
        return 0;
    }

    log_event("Shopping cart cleared");

    printf("{\"success\":true,\"message\":\"Cart cleared successfully\"}");

    mysql_close(conn);
    return 0;
}
