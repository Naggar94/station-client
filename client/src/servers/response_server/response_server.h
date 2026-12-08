#ifndef RESPONSE_SERVER_H
#define RESPONSE_SERVER_H

#include "packet_builder.h"
#include "connect_server.h"

int check_response_connection(char* command, frame_packet_t* response_frame_packet, server_conn_t* g_server, uint32_t* g_sequence_number);

#endif