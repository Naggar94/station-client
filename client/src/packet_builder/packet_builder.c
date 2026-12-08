#include "packet_builder.h"
#include "byte_order.h"
#include <string.h>
#include <stdio.h>

uint32_t frame_compute_crc32(const uint8_t *data, size_t length) {
    uint32_t crc = 0xFFFFFFFFU;

    if (data == NULL) {
        return 0U;
    }

    for (size_t i = 0; i < length; i++) {
        crc ^= (uint32_t)data[i];
        for (uint8_t bit = 0; bit < 8U; bit++) {
            if ((crc & 1U) != 0U) {
                crc = (crc >> 1) ^ 0xEDB88320U;
            } else {
                crc >>= 1;
            }
        }
    }

    return ~crc;
}

frame_status_t frame_init(frame_packet_t *packet,
                          uint32_t sequence,
                          uint64_t timestamp_ms,
                          const command_t *payload) {
    if (packet == NULL || payload == NULL) {
        return FRAME_ERR_NULL_PTR;
    }

    command_t payload_copy = *payload;
    uint8_t serialized_command[FRAME_MAX_PAYLOAD_SIZE];
    size_t serialized_command_len = 0U;
    cmd_status_t command_status = command_serialize(
        &payload_copy,
        serialized_command,
        sizeof(serialized_command),
        &serialized_command_len
    );
    if (command_status == CMD_ERR_INVALID_LENGTH) {
        return FRAME_ERR_PAYLOAD_TOO_LARGE;
    }
    if (command_status != CMD_OK || serialized_command_len > FRAME_MAX_PAYLOAD_SIZE) {
        return FRAME_ERR_INVALID_COMMAND;
    }

    memset(packet, 0, sizeof(frame_packet_t));

    packet->magic[0]     = FRAME_MAGIC_BYTE_0;
    packet->magic[1]     = FRAME_MAGIC_BYTE_1;
    packet->version      = FRAME_PROTOCOL_VERSION;
    packet->sequence     = sequence;
    packet->timestamp_ms = timestamp_ms;
    packet->payload_len  = (uint16_t)serialized_command_len;
    packet->payload      = payload_copy;

    return FRAME_OK;
}

command_t *frame_get_command(frame_packet_t *packet) {
    return packet == NULL ? NULL : &packet->payload;
}

frame_status_t frame_serialize(frame_packet_t *packet,
                               uint8_t *out_buffer,
                               size_t out_buffer_capacity,
                               size_t *out_serialized_len) {
    if (packet == NULL || out_buffer == NULL || out_serialized_len == NULL) {
        return FRAME_ERR_NULL_PTR;
    }

    uint8_t serialized_command[FRAME_MAX_PAYLOAD_SIZE];
    size_t serialized_command_len = 0U;
    cmd_status_t command_status = command_serialize(
        &packet->payload,
        serialized_command,
        sizeof(serialized_command),
        &serialized_command_len
    );
    if (command_status == CMD_ERR_INVALID_LENGTH) {
        return FRAME_ERR_PAYLOAD_TOO_LARGE;
    }
    if (command_status != CMD_OK || serialized_command_len > FRAME_MAX_PAYLOAD_SIZE) {
        return FRAME_ERR_INVALID_COMMAND;
    }

    size_t checksum_region_len = FRAME_HEADER_SIZE + serialized_command_len;
    size_t total_frame_len     = checksum_region_len + FRAME_CRC_SIZE;

    if (out_buffer_capacity < total_frame_len) {
        return FRAME_ERR_BUFFER_TOO_SMALL;
    }

    packet->payload_len = (uint16_t)serialized_command_len;

    /* Bytes 0..1: Magic */
    out_buffer[0] = packet->magic[0];
    out_buffer[1] = packet->magic[1];

    /* Byte 2: Version */
    out_buffer[2] = packet->version;

    /* Bytes 3..6: Sequence (Big-Endian) */
    write_u32_be(&out_buffer[3], packet->sequence);

    /* Bytes 7..14: Timestamp in ms (Big-Endian) */
    write_u64_be(&out_buffer[7], packet->timestamp_ms);

    /* Bytes 15..16: Payload Length (Big-Endian) */
    write_u16_be(&out_buffer[15], packet->payload_len);

    /* Bytes 17..(16 + n): Serialized command */
    memcpy(&out_buffer[FRAME_HEADER_SIZE], serialized_command, serialized_command_len);

    /* Bytes (17 + n)..(20 + n): CRC-32 over bytes 0..(16 + n) */
    uint32_t crc = frame_compute_crc32(out_buffer, checksum_region_len);
    packet->crc32 = crc;
    write_u32_be(&out_buffer[checksum_region_len], crc);

    *out_serialized_len = total_frame_len;
    return FRAME_OK;
}

frame_status_t frame_deserialize(const uint8_t *buffer,
                                size_t buffer_size,
                                size_t *cursor,
                                frame_packet_t *out_packet,
                                bool payload_free) {
    if (buffer == NULL || cursor == NULL || out_packet == NULL) {
        return FRAME_ERR_NULL_PTR;
    }

    if (*cursor >= buffer_size) {
        return FRAME_ERR_INVALID_CURSOR;
    }

    while (*cursor < buffer_size && buffer[*cursor] != FRAME_MAGIC_BYTE_0) {
        (*cursor)++;
    }

    if (*cursor >= buffer_size) {
        return FRAME_CONSUMED_BUFFER;
    }

    size_t remaining = buffer_size - *cursor;
    if (remaining < FRAME_HEADER_SIZE) {
        return FRAME_INCOMPLETE;
    }

    const uint8_t *frame = &buffer[*cursor];
    if (frame[1] != FRAME_MAGIC_BYTE_1) {
        (*cursor)++;
        return FRAME_ERR_INVALID_MAGIC;
    }

    if (frame[2] != FRAME_PROTOCOL_VERSION) {
        (*cursor)++;
        return FRAME_ERR_INVALID_VERSION;
    }

    uint16_t payload_len = read_u16_be(&frame[FRAME_PAYLOAD_SIZE_INDEX]);
    if (payload_len > FRAME_MAX_PAYLOAD_SIZE) {
        (*cursor)++;
        return FRAME_ERR_PAYLOAD_TOO_LARGE;
    }

    size_t checksum_region_len = FRAME_HEADER_SIZE + (size_t)payload_len;
    size_t total_frame_len = checksum_region_len + FRAME_CRC_SIZE;
    if (remaining < total_frame_len) {
        return FRAME_INCOMPLETE;
    }

    uint32_t expected_crc = frame_compute_crc32(frame, checksum_region_len);
    uint32_t actual_crc = read_u32_be(&frame[checksum_region_len]);
    if (expected_crc != actual_crc) {
        (*cursor)++;
        return FRAME_ERR_CHECKSUM;
    }

    if (!payload_free && (payload_len == 0U || frame[FRAME_HEADER_SIZE] != CMD_SYNC_BYTE)) {
        (*cursor)++;
        return FRAME_ERR_INVALID_COMMAND;
    }

    command_t command;
    if (!payload_free) {
        size_t command_cursor = 0U;
        cmd_status_t command_status = command_deserialize(
            &frame[FRAME_HEADER_SIZE],
            payload_len,
            &command_cursor,
            &command
        );
        if (command_status != CMD_OK || command_cursor != payload_len) {
            (*cursor)++;
            return command_status == CMD_ERR_CHECKSUM
                ? FRAME_ERR_COMMAND_CHECKSUM
                : FRAME_ERR_INVALID_COMMAND;
        }
    }

    memset(out_packet, 0, sizeof(*out_packet));
    out_packet->magic[0] = frame[FRAME_MAGIC_INDEX];
    out_packet->magic[1] = frame[FRAME_MAGIC_INDEX + 1];
    out_packet->version = frame[FRAME_VERSION_INDEX];
    out_packet->sequence = read_u32_be(&frame[FRAME_SEQUENCE_INDEX]);
    out_packet->timestamp_ms = read_u64_be(&frame[FRAME_TIMESTAMP_INDEX]);
    out_packet->payload_len = payload_len;
    out_packet->payload = command;
    out_packet->crc32 = actual_crc;

    *cursor += total_frame_len;
    return FRAME_OK;
}