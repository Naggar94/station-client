#ifndef METRIC_CONFIG_H
#define METRIC_CONFIG_H

#include "commands_list.h"

static inline metric_id_t get_metric_id_from_command(const char *cmd) {
    if (strcmp(cmd, CMD_TEMP) == 0) {
        return METRIC_ID_OBC_TEMPERATURE;
    } else if (strcmp(cmd, CMD_BATTERY) == 0) {
        return METRIC_ID_BATTERY_VOLTAGE;
    } else if (strcmp(cmd, CMD_UPTIME) == 0) {
        return METRIC_ID_UPTIME;
    } else if (strcmp(cmd, CMD_RESET_COUNT) == 0) {
        return METRIC_ID_RESET_COUNT;
    } else {
        return (metric_id_t)0U; /* Invalid metric ID */
    }
}

#endif