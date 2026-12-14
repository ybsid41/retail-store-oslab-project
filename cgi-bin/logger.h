
#ifndef LOGGER_H
#define LOGGER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <errno.h>

#define LOG_FILE "/var/log/retail-store/store.log"

static void log_event(const char *event)
{
    int fd = open(LOG_FILE, O_WRONLY | O_CREAT | O_APPEND, 0640);

    if (fd == -1) {
        perror("Unable to open log file");
        return;
    }

    // Acquire an exclusive write lock on the log file.
    struct flock lock;
    memset(&lock, 0, sizeof(lock));

    lock.l_type = F_WRLCK;
    lock.l_whence = SEEK_SET;
    lock.l_start = 0;
    lock.l_len = 0;  // Lock the entire file.

    while (fcntl(fd, F_SETLKW, &lock) == -1) {
        if (errno == EINTR)
            continue;

        perror("Unable to acquire file lock");
        close(fd);
        return;
    }

    // Generate timestamp.
    time_t now = time(NULL);
    struct tm time_info;
    char timestamp[30];

    if (localtime_r(&now, &time_info) != NULL) {
        strftime(timestamp, sizeof(timestamp),
                 "%Y-%m-%d %H:%M:%S", &time_info);
    } else {
        strcpy(timestamp, "unknown-time");
    }

    // Prepare the log entry.
    char buffer[1024];

    int length = snprintf(buffer, sizeof(buffer),
                          "[%s] PID=%ld: %s\n",
                          timestamp, (long)getpid(), event);

    if (length > 0 && length < (int)sizeof(buffer)) {
        ssize_t written = 0;

        while (written < length) {
            ssize_t result = write(fd, buffer + written,
                                   (size_t)(length - written));

            if (result == -1) {
                if (errno == EINTR)
                    continue;

                perror("Unable to write log entry");
                break;
            }

            written += result;
        }
    }

    // Release the lock.
    lock.l_type = F_UNLCK;

    if (fcntl(fd, F_SETLK, &lock) == -1)
        perror("Unable to release file lock");

    close(fd);
}

#endif
