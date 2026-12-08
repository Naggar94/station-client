#ifndef COMMAND_SERVER_H
#define COMMAND_SERVER_H

#include "packet_builder.h"
#include "commands_list.h"
#include "connect_server.h"
#include "tcp_client.h"

frame_status_t create_ping_frame(uint32_t correlation_id,
                              uint32_t sequence,
                              uint8_t *out_buffer,
                              size_t out_buffer_capacity,
                              size_t *out_serialized_len);

frame_status_t create_metric_frame(uint32_t correlation_id,
                              uint32_t sequence,
                              metric_id_t metric_id,
                              uint8_t *out_buffer,
                              size_t out_buffer_capacity,
                              size_t *out_serialized_len);

frame_status_t choose_frame(char* cmd,
                            uint32_t correlation_id,
                            uint32_t sequence,
                            metric_id_t metric_id,
                            uint8_t *out_buffer,
                            size_t out_buffer_capacity,
                            size_t *out_serialized_len);

int create_request(uint8_t *request_frame, 
    size_t *request_frame_len,
    server_conn_t* g_server, 
    tcp_send_state_t* command_send_state);

#endif