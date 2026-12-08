#ifndef COMMAND_BUILDER_H
#define COMMAND_BUILDER_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include "command_config.h"
#include "commands_list.h"
#include "command_payload_response.h"

#define CMD_RESPONSE_FLAG_MASK      0x80U   /**< Bit 7 set indicates a response/error command */

typedef enum {
    /* Request Types */
    COMMAND_TYPE_PING            = 0x01,
    COMMAND_TYPE_GET_METRIC      = 0x02,

    /* Response Types */
    COMMAND_TYPE_PONG            = 0x81,
    COMMAND_TYPE_METRIC_RESPONSE = 0x82,
    COMMAND_TYPE_ERROR           = 0xFF
} command_type_t;

typedef enum {
    CMD_OK                   =  0,  /**< Complete, valid command parsed */
    CMD_INCOMPLETE           =  1,  /**< Need more bytes from the network */
    CMD_ERR_NULL_PTR         = -1,
    CMD_ERR_INVALID_TYPE     = -2,
    CMD_ERR_INVALID_LENGTH   = -3,
    CMD_ERR_BUFFER_TOO_SMALL = -4,
    CMD_ERR_CHECKSUM         = -5,  /**< Checksum mismatch (corrupted frame) */
    CMD_ERR_INVALID_CURSOR   = -6,  /**< *cursor > buf_size */
    CMD_ERR_INVALID_METRIC   = -7
} cmd_status_t;

typedef struct {
    uint8_t sync;
    uint8_t type;
    uint8_t length;
    uint8_t payload[CMD_MAX_PAYLOAD_LEN];
    uint8_t checksum;
} command_t;

static inline uint8_t cmd_calculate_checksum(uint8_t type, uint8_t length, const uint8_t *payload) {
    uint8_t sum = type + length;
    if (payload != NULL) {
        for (uint8_t i = 0; i < length; i++) {
            sum += payload[i];
        }
    }
    return sum; /* Unsigned 8-bit overflow naturally performs modulo 256 */
}

static inline bool cmd_is_valid_type(uint8_t type) {
    switch ((command_type_t)type) {
        case COMMAND_TYPE_PING:
        case COMMAND_TYPE_GET_METRIC:
        case COMMAND_TYPE_PONG:
        case COMMAND_TYPE_METRIC_RESPONSE:
        case COMMAND_TYPE_ERROR:
            return true;
        default:
            return false;
    }
}

static inline bool is_valid_response(uint8_t type) {
    switch ((command_type_t)type) {
        case COMMAND_TYPE_PONG:
        case COMMAND_TYPE_METRIC_RESPONSE:
        case COMMAND_TYPE_ERROR:
            return true;
        default:
            return false;
    }
}

static inline command_type_t get_request_from_command(const char* cmd) {
    if (strcmp(cmd, CMD_PING) == 0) {
        return COMMAND_TYPE_PING;
    } else if (
        strcmp(cmd, CMD_TEMP) == 0 ||
        strcmp(cmd, CMD_BATTERY) == 0 ||
        strcmp(cmd, CMD_UPTIME) == 0 ||
        strcmp(cmd, CMD_RESET_COUNT) == 0
    ) {
        return COMMAND_TYPE_GET_METRIC;
    } else {
        return (command_type_t)0U; /* Invalid command type */
    }
}

static inline command_type_t get_response_from_command(const char* cmd) {
    if (strcmp(cmd, CMD_PING) == 0) {
        return COMMAND_TYPE_PONG;
    } else if (
        strcmp(cmd, CMD_TEMP) == 0 ||
        strcmp(cmd, CMD_BATTERY) == 0 ||
        strcmp(cmd, CMD_UPTIME) == 0 ||
        strcmp(cmd, CMD_RESET_COUNT) == 0
    ) {
        return COMMAND_TYPE_METRIC_RESPONSE;
    } else {
        return (command_type_t)0U; /* Invalid command type */
    }
}

static inline uint8_t get_expected_frame_size(const char* cmd) {
    if (strcmp(cmd, CMD_PING) == 0) {
        return PONG_FRAME_SIZE;
    } else if (strcmp(cmd, CMD_TEMP) == 0) {
        return TEMP_FRAME_SIZE;
    } else if (strcmp(cmd, CMD_BATTERY) == 0) {
        return BATTERY_FRAME_SIZE;
    } else if (strcmp(cmd, CMD_UPTIME) == 0) {
        return UPTIME_FRAME_SIZE;
    } else if (strcmp(cmd, CMD_RESET_COUNT) == 0) {
        return RSTCNT_FRAME_SIZE;
    } else {
        return 0U; /* Invalid command type */
    }
}

/**
 * @brief Initializes a command_t structure with valid framing and checksum.
 *
 * @param cmd     Pointer to the command_t instance to initialize.
 * @param type    Command command type.
 * @param payload Pointer to payload bytes (may be NULL if length == 0).
 * @param length  Number of bytes in payload (0 to CMD_MAX_PAYLOAD_LEN).
 * @return CMD_OK on success, or a negative cmd_status_t error code.
 */
cmd_status_t command_init(command_t *cmd, command_type_t type, const uint8_t *payload, uint8_t length);

/**
 * @brief Serializes an initialized command_t into a raw byte buffer for TCP transmission.
 *
 * @param cmd         Pointer to the source command_t structure.
 * @param out_buf     Destination byte buffer.
 * @param buf_size    Capacity of out_buf in bytes.
 * @param written_len Optional output pointer set to the total serialized byte count.
 * @return CMD_OK on success, or a negative cmd_status_t error code.
 */
cmd_status_t command_serialize(const command_t *cmd, uint8_t *out_buf, size_t buf_size, size_t *written_len);

/**
 * @brief Parses the next valid command from a TCP receive buffer.
 *
 * Scans from *cursor for CMD_SYNC_BYTE, validates header and checksum, and
 * fills out_cmd on success. Updates *cursor to reflect all consumed bytes.
 *
 * @param buf       Pointer to the incoming network byte buffer.
 * @param buf_size  Total number of valid bytes currently in buf.
 * @param cursor    In/out read offset in buf. Updated on every call:
 *                  - CMD_OK: points immediately after the parsed command.
 *                  - CMD_INCOMPLETE: points to the candidate SYNC byte so
 *                    unconsumed partial frame bytes can be retained/shifted.
 *                  - Error: advances past the invalid SYNC byte to allow resync.
 * @param out_cmd   Destination command_t populated when CMD_OK is returned.
 * @return CMD_OK, CMD_INCOMPLETE, or a negative cmd_status_t error code.
 */
cmd_status_t command_deserialize(
    const uint8_t *buf,
    size_t buf_size,
    size_t *cursor,
    command_t *out_cmd
);

uint8_t metric_discovery(const command_t *cmd);

cmd_status_t validate_metric_payload(const command_t *cmd,
                                            uint8_t expected_metric_id,
                                            uint8_t expected_length);

cmd_status_t command_metric_deserialize_temp_payload(const command_t *cmd, command_temp_payload_t* payload);

cmd_status_t command_metric_deserialize_battery_payload(const command_t *cmd, command_battery_payload_t* payload);

cmd_status_t command_metric_deserialize_uptime_payload(const command_t *cmd, command_uptime_payload_t* payload);

cmd_status_t command_metric_deserialize_rstcnt_payload(const command_t *cmd, command_rstcnt_payload_t* payload);


#endif