
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mysql/mysql.h>
#include "db_config.h"

int main(void) {
    printf("Content-Type: application/json\r\n\r\n");

    char *length_str = getenv("CONTENT_LENGTH");

    if (getenv("REQUEST_METHOD") == NULL ||
        strcmp(getenv("REQUEST_METHOD"), "POST") != 0) {
        printf("{\"success\":false,\"error\":\"POST required\"}");
        return 0;
    }

    if (length_str == NULL) {
        printf("{\"success\":false,\"error\":\"Missing request body\"}");
        return 0;
    }

    long length = strtol(length_str, NULL, 10);

    if (length <= 0 || length > 1024) {
        printf("{\"success\":false,\"error\":\"Invalid request body\"}");
        return 0;
    }

    char body[1025];
    if (fread(body, 1, length, stdin) != (size_t)length) {
        printf("{\"success\":false,\"error\":\"Could not read request\"}");
        return 0;
    }
    body[length] = '\0';

    int product_id = 0;
    int quantity = 1;

    char *token = strtok(body, "&");

    while (token != NULL) {
        char *endptr;

        if (strncmp(token, "product_id=", 11) == 0) {
            long value = strtol(token + 11, &endptr, 10);
            if (*endptr != '\0' || endptr == token + 11 ||
                value <= 0 || value > 2147483647)
                product_id = 0;
            else
                product_id = (int)value;
        }
        else if (strncmp(token, "quantity=", 9) == 0) {
            long value = strtol(token + 9, &endptr, 10);
            if (*endptr != '\0' || endptr == token + 9 ||
                value <= 0 || value > 100)
                quantity = 0;
            else
                quantity = (int)value;
        }

        token = strtok(NULL, "&");
    }

    if (product_id <= 0 || quantity <= 0 || quantity > 100) {
        printf("{\"success\":false,\"error\":\"Invalid product or quantity\"}");
        return 0;
    }

    MYSQL *conn = mysql_init(NULL);

    if (!conn || !mysql_real_connect(conn, DB_HOST, DB_USER,
                                     DB_PASS, DB_NAME, 0, NULL, 0)) {
        printf("{\"success\":false,\"error\":\"Database connection failed\"}");
        if (conn) mysql_close(conn);
        return 0;
    }

    MYSQL_STMT *stmt = mysql_stmt_init(conn);

    const char *query =
        "INSERT INTO cart_items (product_id, quantity) "
        "SELECT id, ? FROM products WHERE id = ? AND stock >= ? "
        "ON DUPLICATE KEY UPDATE quantity = quantity + VALUES(quantity)";

    if (!stmt || mysql_stmt_prepare(stmt, query, strlen(query)) != 0) {
        printf("{\"success\":false,\"error\":\"Query preparation failed\"}");
        if (stmt) mysql_stmt_close(stmt);
        mysql_close(conn);
        return 0;
    }

    MYSQL_BIND bind[3] = {0};

    bind[0].buffer_type = MYSQL_TYPE_LONG;
    bind[0].buffer = &quantity;

    bind[1].buffer_type = MYSQL_TYPE_LONG;
    bind[1].buffer = &product_id;

    bind[2].buffer_type = MYSQL_TYPE_LONG;
    bind[2].buffer = &quantity;

    if (mysql_stmt_bind_param(stmt, bind) != 0 || mysql_stmt_execute(stmt) != 0) {
        printf("{\"success\":false,\"error\":\"Could not add product\"}");
    } else if (mysql_stmt_affected_rows(stmt) == 0) {
        printf("{\"success\":false,\"error\":\"Product not found or insufficient stock\"}");
    } else {
        printf("{\"success\":true,\"message\":\"Product added to cart\"}");
    }

    mysql_stmt_close(stmt);
    mysql_close(conn);

    return 0;
}
