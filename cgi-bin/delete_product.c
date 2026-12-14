
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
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
            char *end;
            long value = strtol(hex, &end, 16);

            if (*end != '\0' || value == 0)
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

    /* Read request body. */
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
        content_length <= 0 || content_length > 1024)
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

    /* Extract product ID. */
    char id_str[30] = "";
    char *saveptr;
    char *pair = strtok_r(body, "&", &saveptr);

    while (pair != NULL)
    {
        char *equals = strchr(pair, '=');

        if (equals != NULL)
        {
            *equals = '\0';

            if (strcmp(pair, "id") == 0)
            {
                snprintf(id_str, sizeof(id_str), "%s", equals + 1);

                if (!url_decode(id_str))
                {
                    free(body);
                    error_response("Invalid URL encoding.");
                    return 1;
                }

                break;
            }
        }

        pair = strtok_r(NULL, "&", &saveptr);
    }

    free(body);

    if (id_str[0] == '\0')
    {
        error_response("Product ID is required.");
        return 1;
    }

    /* Validate ID. */
    errno = 0;
    long long id = strtoll(id_str, &endptr, 10);

    if (errno != 0 || endptr == id_str || *endptr != '\0' || id <= 0)
    {
        error_response("Invalid product ID.");
        return 1;
    }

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

    /* Prepare DELETE query. */
    MYSQL_STMT *stmt = mysql_stmt_init(conn);

    if (stmt == NULL)
    {
        error_response("Could not initialize database statement.");
        mysql_close(conn);
        return 1;
    }

    const char *query = "DELETE FROM products WHERE id = ?";

    if (mysql_stmt_prepare(stmt, query, strlen(query)) != 0)
    {
        error_response("Could not prepare database statement.");
        mysql_stmt_close(stmt);
        mysql_close(conn);
        return 1;
    }

    /* Bind product ID. */
    MYSQL_BIND param;
    memset(&param, 0, sizeof(param));

    param.buffer_type = MYSQL_TYPE_LONGLONG;
    param.buffer = &id;

    if (mysql_stmt_bind_param(stmt, &param) != 0 ||
        mysql_stmt_execute(stmt) != 0)
    {
        error_response("Could not delete product.");
        mysql_stmt_close(stmt);
        mysql_close(conn);
        return 1;
    }

    my_ulonglong affected = mysql_stmt_affected_rows(stmt);

    if (affected == 0)
    {
        printf("{\"success\":false,\"error\":\"Product not found.\"}");
    }
    else
    {
        log_event("Product deleted successfully");
        printf("{\"success\":true,\"message\":\"Product deleted successfully.\"}");
    }

    mysql_stmt_close(stmt);
    mysql_close(conn);

    return 0;
}
