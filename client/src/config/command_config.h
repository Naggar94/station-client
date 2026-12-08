#ifndef COMMAND_CONFIG_H
#define COMMAND_CONFIG_H

#define CMD_SYNC_BYTE               0x7EU   /**< Start-of-frame delimiter */
#define CMD_MAX_PAYLOAD_LEN         252U
#define CMD_CHECKSUM_SIZE           1U

/* Header & Overhead Sizes */
#define CMD_HEADER_SIZE             3U                                                /* 3 bytes */
#define CMD_OVERHEAD_SIZE           (CMD_HEADER_SIZE + CMD_CHECKSUM_SIZE)             /* 4 bytes */

/* Offsets */
#define CMD_OFFSET_SYNC             0U
#define CMD_OFFSET_TYPE             1U
#define CMD_OFFSET_LENGTH           2U
#define CMD_OFFSET_PAYLOAD          3U
#define CMD_OFFSET_CHECKSUM(len)    (CMD_OFFSET_PAYLOAD + (len))

#define PONG_FRAME_SIZE             29U
#define TEMP_FRAME_SIZE             34U
#define BATTERY_FRAME_SIZE          32U
#define UPTIME_FRAME_SIZE           34U
#define RSTCNT_FRAME_SIZE          32U

#endif