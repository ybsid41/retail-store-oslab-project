
#include <stdio.h>
#include "logger.h"

int main(void)
{
    log_event("Test log entry 1");
    log_event("Test log entry 2");
    log_event("Logger is working correctly");

    printf("Log entries generated successfully.\n");

    return 0;
}
