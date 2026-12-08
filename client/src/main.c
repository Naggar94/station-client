/* main.c */
#include "connect_server.h"
#include "app_config.h"
#include "frame_composer.h"
#include "timestamp_helper.h"
#include "byte_order.h"
#include "command_server.h"
#include "ack_server.h"
#include "response_server.h"

#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>

static tcp_send_state_t command_send_state = { NULL, 0U, 0U };
static uint32_t g_sequence_number = 1U;

static server_conn_t g_servers[] = {
    { "GROUND_STATION_COMMAND", GROUND_STATION_HOST, COMMAND_PORT, false, true, { -1, -1 } },
    { "GROUND_STATION_ACK", GROUND_STATION_HOST, ACK_PORT, true, false, { -1, -1 } },
    { "GROUND_STATION_RESPONSE", GROUND_STATION_HOST, RESPONSE_PORT, true, false, { -1, -1 } },
};

#define NUM_SERVERS ((int)(sizeof(g_servers) / sizeof(g_servers[0])))

int main(void)
{
    int rc = 0;

    /* ---- connect to all three servers ---- */
    for (int i = 0; i < NUM_SERVERS; i++) {
        if (server_up(&g_servers[i]) != 0) {
            rc = 1;
            goto cleanup;
        }
    }

    /*
     * Event loop placeholder. The next snippet will add a tcp_client_wait()
     * loop here that drains each ready fd (edge-triggered contract).
     */
    fprintf(stdout, "All %d servers connected. Entering event loop...\n",
            NUM_SERVERS);
    for (;;) {
        char buffer[256];
        char *input = fgets(buffer, sizeof(buffer), stdin);
        if (input != NULL) {
            input[strcspn(input, "\r\n")] = '\0';
            if (is_valid_command(input)) {
                uint8_t request_frame[FRAME_MAX_PAYLOAD_SIZE] = {0};
                size_t request_frame_len = 0U;
                if (choose_frame(input, g_sequence_number, g_sequence_number, get_metric_id_from_command(input), request_frame, sizeof(request_frame), &request_frame_len) != FRAME_OK) {
                    fprintf(stderr, "Failed to create ping frame.\n");
                    rc = 1;
                    goto cleanup;
                }

                //Clearing response connection buffer, no need to parse queued health checks.
                clear_socket_buffer(&g_servers[2].cli);

                //Sending Command
                create_request(request_frame, &request_frame_len, &g_servers[0], &command_send_state);

                //Checking ACK Connection
                frame_packet_t *ack_frame_packet = malloc(sizeof(frame_packet_t));
                if (check_ack_connection(ack_frame_packet, &g_servers[1], &g_sequence_number) < 0) {
                    printf("Failed to send command, Please try again\n");
                    continue;
                }
                free(ack_frame_packet);

                //Checking Response Connection
                frame_packet_t *response_frame_packet = malloc(sizeof(frame_packet_t));
                check_response_connection(input, response_frame_packet, &g_servers[2], &g_sequence_number);
                free(response_frame_packet);

                g_sequence_number++;
            }
        }
    }

cleanup:
    for (int i = 0; i < NUM_SERVERS; i++) {
        tcp_client_destroy(&g_servers[i].cli);
    }
    return rc;
}