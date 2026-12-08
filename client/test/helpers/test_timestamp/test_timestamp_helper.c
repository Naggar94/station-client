#include "test_timestamp_helper.h"
#include "timestamp_helper.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int test_timestamp_formatting(void)
{
    static const struct {
        uint64_t timestamp_ms;
        const char *expected;
    } cases[] = {
        { 0U, "1970-01-01T00:00:00.000Z" },
        { 1U, "1970-01-01T00:00:00.001Z" },
        { 999U, "1970-01-01T00:00:00.999Z" },
        { 1000U, "1970-01-01T00:00:01.000Z" },
        { 1700000000123ULL, "2023-11-14T22:13:20.123Z" }
    };
    int failures = 0;

    for (size_t i = 0U; i < sizeof(cases) / sizeof(cases[0]); i++) {
        char *actual = timestamp_to_string(cases[i].timestamp_ms);
        if (actual == NULL || strcmp(actual, cases[i].expected) != 0) {
            fprintf(stderr, "FAIL timestamp format %llu: expected '%s', got '%s'\n",
                    (unsigned long long)cases[i].timestamp_ms,
                    cases[i].expected,
                    actual == NULL ? "(null)" : actual);
            failures++;
        }
        free(actual);
    }

    return failures;
}

int test_timestamp_now(void)
{
    uint64_t before = timestamp_now_ms();
    uint64_t after = timestamp_now_ms();
    if (before == 0U || after == 0U || after < before) {
        fprintf(stderr, "FAIL timestamp_now_ms returned invalid or decreasing time\n");
        return 1;
    }

    char *formatted = timestamp_to_string(after);
    if (formatted == NULL) {
        fprintf(stderr, "FAIL timestamp_now_ms value could not be formatted\n");
        return 1;
    }
    free(formatted);
    return 0;
}