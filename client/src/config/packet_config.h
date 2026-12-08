#ifndef PACKET_CONFIG_H
#define PACKET_CONFIG_H

#define FRAME_MAGIC_BYTE_0      0x47U
#define FRAME_MAGIC_BYTE_1      0x53U
#define FRAME_PROTOCOL_VERSION  0x01U
#define FRAME_HEADER_SIZE       17U   /* 2 (magic) + 1 (version) + 4 (seq) + 8 (timestamp) + 2 (payload_length) */
#define FRAME_MAX_PAYLOAD_SIZE  256U
#define FRAME_CRC_SIZE          4U
#define FRAME_MAX_TOTAL_SIZE    (FRAME_HEADER_SIZE + FRAME_MAX_PAYLOAD_SIZE + FRAME_CRC_SIZE)

#endif