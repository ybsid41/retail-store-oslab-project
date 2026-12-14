
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <mysql/mysql.h>
#include "db_config.h"
#include "logger.h"
#include <ctype.h>

int url_decode(char *str)
{
    char *src = str;
    char *dst = str;

    while (*src)
    {
        if (*src == '+')
        {
            *dst++ = ' ';
            src++;
        }
        else if (*src == '%')
        {
            if (!src[1] || !src[2] ||
                !isxdigit((unsigned char)src[1]) ||
                !isxdigit((unsigned char)src[2]))
                return 0;

            char hex[3] = {src[1], src[2], '\0'};
            char *endptr;
            long value = strtol(hex, &endptr, 16);

            if (*endptr != '\0' || value == 0)
                return 0;

            *dst++ = (char)value;
            src += 3;
        }
        else
        {
            *dst++ = *src++;
        }
    }

    *dst = '\0';
    return 1;
}

void error_response(const char *message)
{
    printf("{\"success\":false,\"error\":\"%s\"}", message);
}

int main(void)
{
    printf("Content-Type: application/json\r\n\r\n");

    /* Accept only POST requests. */
    char *method = getenv("REQUEST_METHOD");

    if (method == NULL || strcmp(method, "POST") != 0)
    {
        error_response("Only POST requests are allowed.");
        return 1;
    }

    /* Read the request body. */
    char *length_str = getenv("CONTENT_LENGTH");

    if (length_str == NULL)
    {
        error_response("Missing form data.");
        return 1;
    }

    char *endptr;
    errno = 0;
    long content_length = strtol(length_str, &endptr, 10);

    if (errno != 0 || *endptr != '\0' ||
        content_length <= 0 || content_length > 4096)
    {
        error_response("Invalid request size.");
        return 1;
    }

    char *body = calloc(content_length + 1, 1);

    if (body == NULL)
    {
        error_response("Memory allocation failed.");
        return 1;
    }

    if (fread(body, 1, content_length, stdin) !=
        (size_t)content_length)
    {
        free(body);
        error_response("Could not read form data.");
        return 1;
    }

    /* Extract form fields. */
    char id_str[30] = "";
    char name[101] = "";
    char price_str[50] = "";
    char stock_str[50] = "";

    char *saveptr;
    char *pair = strtok_r(body, "&", &saveptr);

    while (pair != NULL)
    {
        char *equals = strchr(pair, '=');

        if (equals != NULL)
        {
            *equals = '\0';

            char *key = pair;
            char *value = equals + 1;

            if (!url_decode(key) || !url_decode(value))
            {
                free(body);
                error_response("Invalid URL encoding.");
                return 1;
            }

            if (strcmp(key, "id") == 0)
                snprintf(id_str, sizeof(id_str), "%s", value);
            else if (strcmp(key, "name") == 0)
                snprintf(name, sizeof(name), "%s", value);
            else if (strcmp(key, "price") == 0)
                snprintf(price_str, sizeof(price_str), "%s", value);
            else if (strcmp(key, "stock") == 0)
                snprintf(stock_str, sizeof(stock_str), "%s", value);
        }

        pair = strtok_r(NULL, "&", &saveptr);
    }

    free(body);

    if (id_str[0] == '\0' || name[0] == '\0' ||
        price_str[0] == '\0' || stock_str[0] == '\0')
    {
        error_response("All fields are required.");
        return 1;
    }

    /* Validate product ID. */
    errno = 0;
    long id = strtol(id_str, &endptr, 10);

    if (errno != 0 || *endptr != '\0' || id <= 0)
    {
        error_response("Invalid product ID.");
        return 1;
    }

    /* Validate price. */
    errno = 0;
    double price = strtod(price_str, &endptr);

    if (errno != 0 || *endptr != '\0' ||
        !isfinite(price) || price <= 0 || price > 99999999.99)
    {
        error_response("Enter a valid positive price.");
        return 1;
    }

    /* Validate stock. */
    errno = 0;
    long stock_value = strtol(stock_str, &endptr, 10);

    if (errno != 0 || *endptr != '\0' ||
        stock_value < 0 || stock_value > INT_MAX)
    {
        error_response("Enter a valid non-negative stock quantity.");
        return 1;
    }

    int stock = (int)stock_value;

    /* Connect to MySQL. */
    MYSQL *conn = mysql_init(NULL);

    if (conn == NULL)
    {
        error_response("Database initialization failed.");
        return 1;
    }

    if (mysql_real_connect(conn, DB_HOST, DB_USER, DB_PASS,
                           DB_NAME, 0, NULL, 0) == NULL)
    {
        error_response("Database connection failed.");
        mysql_close(conn);
        return 1;
    }

    /* Prepare the UPDATE query. */
    MYSQL_STMT *stmt = mysql_stmt_init(conn);

    if (stmt == NULL)
    {
        error_response("Could not initialize database statement.");
        mysql_close(conn);
        return 1;
    }

    const char *query =
        "UPDATE products SET name = ?, price = ?, stock = ? WHERE id = ?";

    if (mysql_stmt_prepare(stmt, query, strlen(query)) != 0)
    {
        error_response("Could not prepare database statement.");
        mysql_stmt_close(stmt);
        mysql_close(conn);
        return 1;
    }

    /* Bind parameters safely. */
    MYSQL_BIND params[4];
    memset(params, 0, sizeof(params));

    unsigned long name_length = strlen(name);

    params[0].buffer_type = MYSQL_TYPE_STRING;
    params[0].buffer = name;
    params[0].buffer_length = sizeof(name);
    params[0].length = &name_length;

    params[1].buffer_type = MYSQL_TYPE_DOUBLE;
    params[1].buffer = &price;

    params[2].buffer_type = MYSQL_TYPE_LONG;
    params[2].buffer = &stock;

    params[3].buffer_type = MYSQL_TYPE_LONGLONG;
    params[3].buffer = &id;

    if (mysql_stmt_bind_param(stmt, params) != 0 ||
        mysql_stmt_execute(stmt) != 0)
    {
        error_response("Could not update product.");
        mysql_stmt_close(stmt);
        mysql_close(conn);
        return 1;
    }
    log_event("Product updated successfully");
    printf("{\"success\":true,\"message\":\"Product update processed successfully.\"}");

    mysql_stmt_close(stmt);
    mysql_close(conn);

    return 0;
}
