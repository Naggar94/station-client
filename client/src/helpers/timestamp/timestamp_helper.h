#ifndef TIMESTAMP_HELPER_H
#define TIMESTAMP_HELPER_H

#include <stdint.h>

/* Returns an ISO 8601 UTC timestamp; the caller must free the returned string. */
char *timestamp_to_string(uint64_t timestamp_ms);

/* Returns Unix time in milliseconds, or 0 if the system clock cannot be read. */
uint64_t timestamp_now_ms(void);

#endif