#ifndef ACK_SERVER_H
#define ACK_SERVER_H

#include "packet_builder.h"
#include "connect_server.h"

#define ACK_FRAME_EXPECTED_SIZE 21

int check_ack_connection(frame_packet_t* ack_frame_packet, server_conn_t* g_server, uint32_t* g_sequence_number);

#endif