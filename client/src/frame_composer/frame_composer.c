#include "frame_composer.h"

#include "byte_order.h"
#include "timestamp_helper.h"

static frame_status_t compose_frame(command_type_t command_type,
                                    const uint8_t *command_payload,
                                    uint8_t command_payload_len,
                                    uint32_t sequence,
                                    uint8_t *out_buffer,
                                    size_t out_buffer_capacity,
                                    size_t *out_serialized_len) {
    command_t command;
    cmd_status_t command_status = command_init(
        &command,
        command_type,
        command_payload,
        command_payload_len
    );
    if (command_status != CMD_OK) {
        return FRAME_ERR_INVALID_COMMAND;
    }

    frame_packet_t frame;
    frame_status_t frame_status = frame_init(
        &frame,
        sequence,
        timestamp_now_ms(),
        &command
    );
    if (frame_status != FRAME_OK) {
        return frame_status;
    }

    return frame_serialize(&frame, out_buffer, out_buffer_capacity, out_serialized_len);
}

frame_status_t frame_compose_ping(uint32_t correlation_id,
                                  uint32_t sequence,
                                  uint8_t *out_buffer,
                                  size_t out_buffer_capacity,
                                  size_t *out_serialized_len) {
    uint8_t command_payload[sizeof(uint32_t)];
    write_u32_be(command_payload, correlation_id);

    return compose_frame(
        COMMAND_TYPE_PING,
        command_payload,
        (uint8_t)sizeof(command_payload),
        sequence,
        out_buffer,
        out_buffer_capacity,
        out_serialized_len
    );
}

frame_status_t frame_compose_metric(uint32_t correlation_id,
                                    metric_id_t metric_id,
                                    uint32_t sequence,
                                    uint8_t *out_buffer,
                                    size_t out_buffer_capacity,
                                    size_t *out_serialized_len) {
    uint8_t command_payload[sizeof(uint32_t) + sizeof(uint8_t)];
    write_u32_be(command_payload, correlation_id);
    command_payload[sizeof(uint32_t)] = (uint8_t)metric_id;

    return compose_frame(
        COMMAND_TYPE_GET_METRIC,
        command_payload,
        (uint8_t)sizeof(command_payload),
        sequence,
        out_buffer,
        out_buffer_capacity,
        out_serialized_len
    );
}