#define _POSIX_C_SOURCE 200809L

#include "timestamp_helper.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

char *timestamp_to_string(uint64_t timestamp_ms) {
    uint64_t seconds = timestamp_ms / 1000U;
    time_t epoch_seconds = (time_t)seconds;
    if ((uint64_t)epoch_seconds != seconds) {
        return NULL;
    }

    struct tm utc_time;
    if (gmtime_r(&epoch_seconds, &utc_time) == NULL) {
        return NULL;
    }

    char date_time[64];
    size_t date_time_len = strftime(date_time, sizeof(date_time), "%Y-%m-%dT%H:%M:%S", &utc_time);
    if (date_time_len == 0U) {
        return NULL;
    }

    char *result = malloc(date_time_len + 6U);
    if (result == NULL) {
        return NULL;
    }

    memcpy(result, date_time, date_time_len);
    (void)snprintf(result + date_time_len, 6U, ".%03uZ", (unsigned)(timestamp_ms % 1000U));
    return result;
}

uint64_t timestamp_now_ms(void) {
    struct timespec current_time;
    if (clock_gettime(CLOCK_REALTIME, &current_time) != 0 || current_time.tv_sec < 0) {
        return 0U;
    }

    uint64_t seconds = (uint64_t)current_time.tv_sec;
    uint64_t milliseconds = (uint64_t)(current_time.tv_nsec / 1000000L);
    if (seconds > (UINT64_MAX - milliseconds) / 1000U) {
        return 0U;
    }

    return seconds * 1000U + milliseconds;
}