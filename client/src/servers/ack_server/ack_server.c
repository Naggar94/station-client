#include "ack_server.h"
#include "app_config.h"
#include "timestamp_helper.h"
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>

int check_ack_connection(frame_packet_t* ack_frame_packet, server_conn_t* g_server, uint32_t* g_sequence_number) {
    tcp_event_t ev[1] = {0};
    uint8_t * ack_buffer = malloc(sizeof(uint8_t) * ACK_FRAME_EXPECTED_SIZE);
    tcp_read_buffer_t buffer = {ack_buffer, 0U, sizeof(ack_buffer)};

    uint64_t ack_check_start_time = timestamp_now_ms();
    bool has_ack_failed = false;

    while (buffer.length < ACK_FRAME_EXPECTED_SIZE) {
        uint64_t now = timestamp_now_ms();
        if (now - ack_check_start_time > ACK_WAIT_TIME) {
            has_ack_failed = true;
            break;
        }

        tcp_client_wait(&g_server->cli, 1000, ev, 1);

        if (ev[0].error && errno != EAGAIN) {
            fprintf(stderr, "Failed to receive ACK: %s\n", strerror(errno));
            return -1;
        } else if (ev[0].readable && ev[0].fd == g_server->cli.fd) {
            tcp_client_read(&g_server->cli, &buffer);
        }
    }
    if (has_ack_failed) {
        fprintf(stderr, "Failed to retrieve the ack frame within the defined waiting time.\n");
        return -1;
    }

    size_t cursor = 0;
    frame_status_t ack_frame_status = frame_deserialize(buffer.data, buffer.length, &cursor, ack_frame_packet, true);
    if (ack_frame_status != FRAME_OK) {
        fprintf(stderr, "Failed to deserialize ACK frame: %d.\n", ack_frame_status);
        return -1;
    }

    if (ack_frame_packet->sequence != *g_sequence_number) {
        fprintf(stderr, "Received ACK with unexpected sequence number: %u\n", ack_frame_packet->sequence);
        return -1;
    }
    free(ack_buffer);

    return 0;
}