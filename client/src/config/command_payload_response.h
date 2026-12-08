#ifndef COMMAND_PAYLOAD_RESPONSE_H
#define COMMAND_PAYLOAD_RESPONSE_H

#define CORRELATION_ID_INDEX 0
#define METRIC_ID_INDEX 4
#define METRIC_VALUE_INDEX 5

#define CMD_RESPONSE_TEMP_PAYLOAD_SIZE 9
#define CMD_RESPONSE_BATTERY_PAYLOAD_SIZE 7
#define CMD_RESPONSE_UPTIME_PAYLOAD_SIZE 9
#define CMD_RESPONSE_RSTCNT_PAYLOAD_SIZE 7

typedef struct {
    uint32_t correlation_id;
    uint8_t metric_id;
    float value;
} command_temp_payload_t;

typedef struct {
    uint32_t correlation_id;
    uint8_t metric_id;
    uint16_t value;
} command_battery_payload_t;

typedef struct {
    uint32_t correlation_id;
    uint8_t metric_id;
    uint32_t value;
} command_uptime_payload_t;

typedef struct {
    uint32_t correlation_id;
    uint8_t metric_id;
    uint16_t value;
} command_rstcnt_payload_t;

#endif