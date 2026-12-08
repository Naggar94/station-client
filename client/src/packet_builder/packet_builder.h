#ifndef PACKET_BUILDER_H
#define PACKET_BUILDER_H

#include <stddef.h>
#include <stdint.h>
#include "packet_config.h"
#include "command_builder.h"

//Indices for the starting bytes of each field in the frame header
#define FRAME_PAYLOAD_SIZE_INDEX 15U
#define FRAME_MAGIC_INDEX 0U
#define FRAME_VERSION_INDEX 2U
#define FRAME_SEQUENCE_INDEX 3U
#define FRAME_TIMESTAMP_INDEX 7U

typedef enum {
    FRAME_OK = 0,
    FRAME_ERR_NULL_PTR = -1,
    FRAME_ERR_PAYLOAD_TOO_LARGE = -2,
    FRAME_ERR_BUFFER_TOO_SMALL = -3,
    FRAME_ERR_INVALID_CURSOR = -4,
    FRAME_ERR_INVALID_MAGIC = -5,
    FRAME_ERR_INVALID_VERSION = -6,
    FRAME_ERR_CHECKSUM = -7,
    FRAME_INCOMPLETE = -8,
    FRAME_ERR_INVALID_COMMAND = -9,
    FRAME_ERR_COMMAND_CHECKSUM = -10,
    FRAME_CONSUMED_BUFFER = -11
} frame_status_t;

typedef struct {
    uint8_t  magic[2];
    uint8_t  version;
    uint32_t sequence;
    uint64_t timestamp_ms;
    uint16_t payload_len;
    command_t payload;
    uint32_t crc32;
} frame_packet_t;

uint32_t frame_compute_crc32(const uint8_t *data, size_t length);

frame_status_t frame_init(frame_packet_t *packet,
                          uint32_t sequence,
                          uint64_t timestamp_ms,
                          const command_t *payload);

command_t *frame_get_command(frame_packet_t *packet);

frame_status_t frame_serialize(frame_packet_t *packet,
                               uint8_t *out_buffer,
                               size_t out_buffer_capacity,
                               size_t *out_serialized_len);

frame_status_t frame_deserialize(const uint8_t *buffer,
                                 size_t buffer_size,
                                 size_t *cursor,
                                 frame_packet_t *out_packet,
                                 bool payload_free);

#endif