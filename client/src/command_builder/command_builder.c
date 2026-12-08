#include "command_config.h"
#include "command_builder.h"
#include "byte_order.h"
#include <string.h>
#include <stdio.h>

cmd_status_t command_init(command_t *cmd, command_type_t type, const uint8_t *payload, uint8_t length) {
    if (cmd == NULL) {
        return CMD_ERR_NULL_PTR;
    }

    if (!cmd_is_valid_type((uint8_t)type)) {
        return CMD_ERR_INVALID_TYPE;
    }

    if (length > CMD_MAX_PAYLOAD_LEN) {
        return CMD_ERR_INVALID_LENGTH;
    }

    if (length > 0U && payload == NULL) {
        return CMD_ERR_NULL_PTR;
    }

    memset(cmd, 0, sizeof(command_t));

    cmd->sync   = CMD_SYNC_BYTE;
    cmd->type   = type;
    cmd->length = length;

    if (length > 0U) {
        memcpy(cmd->payload, payload, length);
    }

    cmd->checksum = cmd_calculate_checksum((uint8_t)type, length, cmd->payload);

    return CMD_OK;
}

cmd_status_t command_serialize(const command_t *cmd, uint8_t *out_buf, size_t buf_size, size_t *written_len) {
    if (cmd == NULL || out_buf == NULL) {
        return CMD_ERR_NULL_PTR;
    }

    if (!cmd_is_valid_type((uint8_t)cmd->type)) {
        return CMD_ERR_INVALID_TYPE;
    }

    if (cmd->length > CMD_MAX_PAYLOAD_LEN) {
        return CMD_ERR_INVALID_LENGTH;
    }

    const size_t total_command_size = (size_t)CMD_OVERHEAD_SIZE + (size_t)cmd->length;

    if (buf_size < total_command_size) {
        return CMD_ERR_BUFFER_TOO_SMALL;
    }

    out_buf[CMD_OFFSET_SYNC]   = CMD_SYNC_BYTE;
    out_buf[CMD_OFFSET_TYPE]   = (uint8_t)cmd->type;
    out_buf[CMD_OFFSET_LENGTH] = cmd->length;

    if (cmd->length > 0U) {
        memcpy(&out_buf[CMD_OFFSET_PAYLOAD], cmd->payload, cmd->length);
    }

    /* Recompute checksum during serialization to guard against post-init struct mutations */
    out_buf[CMD_OFFSET_CHECKSUM(cmd->length)] = cmd_calculate_checksum(
        (uint8_t)cmd->type,
        cmd->length,
        cmd->payload
    );

    if (written_len != NULL) {
        *written_len = total_command_size;
    }

    return CMD_OK;
}

cmd_status_t command_deserialize(
    const uint8_t *buf,
    size_t buf_size,
    size_t *cursor,
    command_t *out_cmd
) {
    if (buf == NULL || cursor == NULL || out_cmd == NULL) {
        return CMD_ERR_NULL_PTR;
    }

    if (*cursor > buf_size) {
        return CMD_ERR_INVALID_CURSOR;
    }

    /* 1. Hunt for the start-of-frame SYNC byte, discarding leading noise */
    while (*cursor < buf_size && buf[*cursor] != CMD_SYNC_BYTE) {
        (*cursor)++;
    }

    size_t remaining = buf_size - *cursor;

    /* 2. Ensure at least the 3-byte header (SYNC + TYPE + LENGTH) has arrived */
    if (remaining < CMD_HEADER_SIZE) {
        return CMD_INCOMPLETE;
    }

    const uint8_t *frame = &buf[*cursor];
    uint8_t raw_type     = frame[CMD_OFFSET_TYPE];
    uint8_t payload_len  = frame[CMD_OFFSET_LENGTH];

    /* 3. Validate header fields early; skip false SYNC byte on failure */
    if (!cmd_is_valid_type(raw_type)) {
        (*cursor)++;
        return CMD_ERR_INVALID_TYPE;
    }

    if (payload_len > CMD_MAX_PAYLOAD_LEN) {
        (*cursor)++;
        return CMD_ERR_INVALID_LENGTH;
    }

    /* 4. Check if the full packet (header + payload + checksum) is available */
    size_t total_packet_size = (size_t)CMD_OVERHEAD_SIZE + (size_t)payload_len;
    if (remaining < total_packet_size) {
        return CMD_INCOMPLETE;
    }

    /* 5. Verify checksum */
    const uint8_t *payload_ptr = &frame[CMD_OFFSET_PAYLOAD];
    uint8_t expected_checksum  = cmd_calculate_checksum(raw_type, payload_len, payload_ptr);
    uint8_t actual_checksum    = frame[CMD_OFFSET_CHECKSUM(payload_len)];

    if (expected_checksum != actual_checksum) {
        /* Advance 1 byte past this SYNC in case a real 0x7E exists inside the bad frame */
        (*cursor)++;
        return CMD_ERR_CHECKSUM;
    }

    /* 6. Populate output struct and advance cursor past the entire packet */
    memset(out_cmd, 0, sizeof(command_t));
    out_cmd->sync     = CMD_SYNC_BYTE;
    out_cmd->type     = raw_type;
    out_cmd->length   = payload_len;
    out_cmd->checksum = actual_checksum;

    if (payload_len > 0U) {
        memcpy(out_cmd->payload, payload_ptr, payload_len);
    }

    *cursor += total_packet_size;
    return CMD_OK;
}

uint8_t metric_discovery(const command_t *cmd) {
    if (cmd->payload == NULL || sizeof(cmd->payload) < 5) {
        return 0;
    }

    return cmd->payload[4];
}

cmd_status_t validate_metric_payload(const command_t *cmd,
                                            uint8_t expected_metric_id,
                                            uint8_t expected_length) {
    if (cmd == NULL) {
        return CMD_ERR_NULL_PTR;
    }

    if (cmd->type != COMMAND_TYPE_METRIC_RESPONSE) {
        return CMD_ERR_INVALID_TYPE;
    }

    if (cmd->length != expected_length) {
        return CMD_ERR_INVALID_LENGTH;
    }

    if (cmd->payload[4] != expected_metric_id) {
        return CMD_ERR_INVALID_METRIC;
    }

    return CMD_OK;
}

cmd_status_t command_metric_deserialize_temp_payload(const command_t *cmd, command_temp_payload_t *payload) {
    cmd_status_t status = validate_metric_payload(
        cmd,
        METRIC_ID_OBC_TEMPERATURE,
        CMD_RESPONSE_TEMP_PAYLOAD_SIZE
    );
    if (status != CMD_OK) {
        return status;
    }

    command_temp_payload_t decoded_payload;
    decoded_payload.correlation_id = read_u32_be(&cmd->payload[CORRELATION_ID_INDEX]);
    decoded_payload.metric_id = cmd->payload[METRIC_ID_INDEX];
    decoded_payload.value = read_f32_le(&cmd->payload[METRIC_VALUE_INDEX]);
    *payload = decoded_payload;
    return CMD_OK;
}

cmd_status_t command_metric_deserialize_battery_payload(const command_t *cmd, command_battery_payload_t *payload) {
    cmd_status_t status = validate_metric_payload(
        cmd,
        METRIC_ID_BATTERY_VOLTAGE,
        CMD_RESPONSE_BATTERY_PAYLOAD_SIZE
    );
    if (status != CMD_OK) {
        return status;
    }

    command_battery_payload_t decoded_payload;
    decoded_payload.correlation_id = read_u32_be(&cmd->payload[CORRELATION_ID_INDEX]);
    decoded_payload.metric_id = cmd->payload[METRIC_ID_INDEX];
    decoded_payload.value = read_u16_le(&cmd->payload[METRIC_VALUE_INDEX]);
    *payload = decoded_payload;
    return CMD_OK;
}

cmd_status_t command_metric_deserialize_uptime_payload(const command_t *cmd, command_uptime_payload_t *payload) {
    cmd_status_t status = validate_metric_payload(
        cmd,
        METRIC_ID_UPTIME,
        CMD_RESPONSE_UPTIME_PAYLOAD_SIZE
    );
    if (status != CMD_OK) {
        return status;
    }

    command_uptime_payload_t decoded_payload;
    decoded_payload.correlation_id = read_u32_be(&cmd->payload[CORRELATION_ID_INDEX]);
    decoded_payload.metric_id = cmd->payload[METRIC_ID_INDEX];
    decoded_payload.value = read_u32_le(&cmd->payload[METRIC_VALUE_INDEX]);
    *payload = decoded_payload;
    return CMD_OK;
}

cmd_status_t command_metric_deserialize_rstcnt_payload(const command_t *cmd, command_rstcnt_payload_t *payload) {
    cmd_status_t status = validate_metric_payload(
        cmd,
        METRIC_ID_RESET_COUNT,
        CMD_RESPONSE_RSTCNT_PAYLOAD_SIZE
    );
    if (status != CMD_OK) {
        return status;
    }

    command_rstcnt_payload_t decoded_payload;
    decoded_payload.correlation_id = read_u32_be(&cmd->payload[CORRELATION_ID_INDEX]);
    decoded_payload.metric_id = cmd->payload[METRIC_ID_INDEX];
    decoded_payload.value = read_u16_le(&cmd->payload[METRIC_VALUE_INDEX]);
    *payload = decoded_payload;
    return CMD_OK;
}