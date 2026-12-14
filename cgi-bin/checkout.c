
#include <stdio.h>
#include <stdlib.h>
#include <mysql/mysql.h>
#include "db_config.h"
#include <string.h>
#include "logger.h"
#include <errno.h>
#include <math.h>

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

    if (mysql_query(conn, "START TRANSACTION")) {
        printf("{\"success\":false,\"error\":\"Transaction failed\"}");
        mysql_close(conn);
        return 0;
    }

    // Lock cart products and verify available stock.
    const char *cart_query =
        "SELECT p.id, p.name, p.price, c.quantity, p.stock "
        "FROM cart_items c "
        "JOIN products p ON c.product_id = p.id "
        "FOR UPDATE";

    if (mysql_query(conn, cart_query)) {
        mysql_query(conn, "ROLLBACK");
        printf("{\"success\":false,\"error\":\"Could not read cart\"}");
        mysql_close(conn);
        return 0;
    }

    MYSQL_RES *result = mysql_store_result(conn);
    MYSQL_ROW row;

    if (result == NULL) {
        mysql_query(conn, "ROLLBACK");
        printf("{\"success\":false,\"error\":\"Could not retrieve cart data\"}");
        mysql_close(conn);
        return 0;
    }

    if (mysql_num_rows(result) == 0) {
        mysql_free_result(result);
        mysql_query(conn, "ROLLBACK");
        printf("{\"success\":false,\"error\":\"Cart is empty\"}");
        mysql_close(conn);
        return 0;
    }

    double total = 0.0;
    int valid = 1;

    while ((row = mysql_fetch_row(result))) {
        char *end_quantity;
        char *end_stock;
        char *end_price;

        errno = 0;
        long quantity = strtol(row[3], &end_quantity, 10);
        if (errno != 0 || end_quantity == row[3] ||
            *end_quantity != '\0') {
            valid = 0;
            break;
        }

        errno = 0;
        long stock = strtol(row[4], &end_stock, 10);
        if (errno != 0 || end_stock == row[4] ||
            *end_stock != '\0') {
            valid = 0;
            break;
        }

        errno = 0;
        double price = strtod(row[2], &end_price);
        if (errno != 0 || end_price == row[2] ||
            *end_price != '\0' || !isfinite(price)) {
            valid = 0;
            break;
        }

        if (quantity <= 0 || stock < 0 ||
            quantity > stock || price <= 0) {
            valid = 0;
            break;
        }

        double item_total = price * quantity;

        if (!isfinite(item_total) || !isfinite(total + item_total)) {
            valid = 0;
            break;
        }

        total += item_total;
    }

    mysql_free_result(result);

    if (!valid) {
        mysql_query(conn, "ROLLBACK");
        printf("{\"success\":false,\"error\":\"Insufficient stock\"}");
        mysql_close(conn);
        return 0;
    }

    // Create the order.
    char query[256];

    snprintf(query, sizeof(query),
             "INSERT INTO orders (total_amount, status) "
             "VALUES (%.2f, 'PLACED')", total);

    if (mysql_query(conn, query)) {
        mysql_query(conn, "ROLLBACK");
        printf("{\"success\":false,\"error\":\"Order creation failed\"}");
        mysql_close(conn);
        return 0;
    }

    long long order_id = mysql_insert_id(conn);

    // Store each purchased item and reduce inventory.
    const char *item_query =
        "INSERT INTO order_items "
        "(order_id, product_id, product_name, price, quantity) "
        "SELECT ?, p.id, p.name, p.price, c.quantity "
        "FROM cart_items c "
        "JOIN products p ON c.product_id = p.id";

    MYSQL_STMT *stmt = mysql_stmt_init(conn);

    if (!stmt || mysql_stmt_prepare(stmt, item_query,
                                    strlen(item_query)) != 0) {
        if (stmt) mysql_stmt_close(stmt);
        mysql_query(conn, "ROLLBACK");
        printf("{\"success\":false,\"error\":\"Could not save order items\"}");
        mysql_close(conn);
        return 0;
    }

    MYSQL_BIND bind = {0};
    bind.buffer_type = MYSQL_TYPE_LONGLONG;
    bind.buffer = &order_id;

    if (mysql_stmt_bind_param(stmt, &bind) != 0 || mysql_stmt_execute(stmt) != 0){
        mysql_stmt_close(stmt);
        mysql_query(conn, "ROLLBACK");
        printf("{\"success\":false,\"error\":\"Could not save order items\"}");
        mysql_close(conn);
        return 0;
    }

    mysql_stmt_close(stmt);

    const char *update_query =
        "UPDATE products p "
        "JOIN cart_items c ON p.id = c.product_id "
        "SET p.stock = p.stock - c.quantity";

    if (mysql_query(conn, update_query)) {
        mysql_query(conn, "ROLLBACK");
        printf("{\"success\":false,\"error\":\"Inventory update failed\"}");
        mysql_close(conn);
        return 0;
    }

    if (mysql_query(conn, "DELETE FROM cart_items")) {
        mysql_query(conn, "ROLLBACK");
        printf("{\"success\":false,\"error\":\"Could not clear cart\"}");
        mysql_close(conn);
        return 0;
    }

    if (mysql_query(conn, "COMMIT")) {
        mysql_query(conn, "ROLLBACK");
        printf("{\"success\":false,\"error\":\"Checkout commit failed\"}");
        mysql_close(conn);
        return 0;
    }
    log_event("Order placed successfully");
    printf("{\"success\":true,\"order_id\":%lld,"
           "\"total\":%.2f,\"message\":\"Order placed successfully\"}",
           order_id, total);

    mysql_close(conn);
    return 0;
}
