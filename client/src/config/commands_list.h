#ifndef COMMANDS_LIST_H
#define COMMANDS_LIST_H

#include <stdbool.h>
#include <string.h>

#define CMD_PING "PING"
#define CMD_TEMP "TEMP"
#define CMD_BATTERY "BATTERY"
#define CMD_UPTIME "UPTIME"
#define CMD_RESET_COUNT "RSTCNT"

typedef enum {
    METRIC_ID_OBC_TEMPERATURE = 0x01,
    METRIC_ID_BATTERY_VOLTAGE = 0x02,
    METRIC_ID_UPTIME = 0x03,
    METRIC_ID_RESET_COUNT = 0x04
} metric_id_t;

static inline bool is_valid_command(const char *cmd)
{
    return cmd != NULL && (
        strcmp(cmd, CMD_PING) == 0 ||
        strcmp(cmd, CMD_TEMP) == 0 ||
        strcmp(cmd, CMD_BATTERY) == 0 ||
        strcmp(cmd, CMD_UPTIME) == 0 ||
        strcmp(cmd, CMD_RESET_COUNT) == 0
    );
}

static inline bool is_valid_metric_id(int8_t metric_id)
{
    return metric_id > 0;
}

#endif