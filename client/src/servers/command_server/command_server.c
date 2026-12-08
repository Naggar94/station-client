#include "command_server.h"
#include "tcp_client.h"
#include "frame_composer.h"
#include <stdio.h>
#include <errno.h>

frame_status_t create_ping_frame(uint32_t correlation_id,
                              uint32_t sequence,
                              uint8_t *out_buffer,
                              size_t out_buffer_capacity,
                              size_t *out_serialized_len) {
    return frame_compose_ping(
        correlation_id,
        sequence,
        out_buffer,
        out_buffer_capacity,
        out_serialized_len
    );
}

frame_status_t create_metric_frame(uint32_t correlation_id,
                              uint32_t sequence,
                              metric_id_t metric_id,
                              uint8_t *out_buffer,
                              size_t out_buffer_capacity,
                              size_t *out_serialized_len) {
    return frame_compose_metric(
        correlation_id,
        metric_id,
        sequence,
        out_buffer,
        out_buffer_capacity,
        out_serialized_len
    );
}

frame_status_t choose_frame(char* cmd,
                            uint32_t correlation_id,
                            uint32_t sequence,
                            metric_id_t metric_id,
                            uint8_t *out_buffer,
                            size_t out_buffer_capacity,
                            size_t *out_serialized_len) {
    if (get_request_from_command(cmd) == COMMAND_TYPE_PING) {
        return create_ping_frame(
            correlation_id,
            sequence,
            out_buffer,
            out_buffer_capacity,
            out_serialized_len
        );
    } else if (get_request_from_command(cmd) == COMMAND_TYPE_GET_METRIC) {
        return create_metric_frame(
            correlation_id,
            sequence,
            metric_id,
            out_buffer,
            out_buffer_capacity,
            out_serialized_len
        );
    } else {
        return FRAME_ERR_INVALID_COMMAND;
    }
}

int create_request(uint8_t *request_frame, 
    size_t *request_frame_len,
    server_conn_t* g_server, 
    tcp_send_state_t* command_send_state) {
    command_send_state->out_buf = request_frame;
    command_send_state->out_len = *request_frame_len;
    command_send_state->out_sent = 0U;
    tcp_client_io_status_t send_status = tcp_client_write(
        &g_server->cli,
        command_send_state
    );
    if (send_status == TCP_CLIENT_IO_ERROR) {
        fprintf(stderr, "Failed to send initial ping: %s\n", strerror(errno));
        return -1;
    } else if (send_status == TCP_CLIENT_IO_WRITE_BUFFER_FULL) {
        tcp_event_t ev[1] = {0};
        for (;;) {
            if (tcp_client_wait(&g_server->cli, 1000, ev, 1) > 0 && ev[0].writable && ev[0].fd == g_server->cli.fd) {
                send_status = tcp_client_write(
                    &g_server->cli,
                    command_send_state
                );
                if (send_status == TCP_CLIENT_IO_ERROR) {
                    fprintf(stderr, "Failed to send initial ping: %s\n", strerror(errno));
                    return -1;
                } else if (send_status == TCP_CLIENT_IO_COMPLETE) {
                    break;
                }
            }
        }
    }
    return 0;
}