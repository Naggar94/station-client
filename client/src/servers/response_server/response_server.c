#include "response_server.h"
#include "app_config.h"
#include "byte_order.h"
#include "timestamp_helper.h"
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>

bool should_timeout(uint64_t captured_time) {
    uint64_t now = timestamp_now_ms();
    if (now - captured_time > RESPONSE_WAIT_TIME) {
        return true;
    }

    return false;
}

int check_response_connection(char* command, frame_packet_t* response_frame_packet, server_conn_t* g_server, uint32_t* g_sequence_number) {
    command_type_t command_type = get_response_from_command(command);
    uint8_t expected_frame_size = get_expected_frame_size(command);

    tcp_event_t ev[1] = {0};
    uint8_t * response_buffer = malloc(sizeof(uint8_t) * expected_frame_size);
    tcp_read_buffer_t buffer = {response_buffer, 0U, expected_frame_size};
    size_t cursor = 0;

    bool connection_lookup = true;
    bool buffer_lookup = true;

    uint64_t response_check_start_time = timestamp_now_ms();
    while (connection_lookup == true) {
        if (should_timeout(response_check_start_time)) {
            connection_lookup = false;
            continue;
        }

        buffer_lookup = true;
        while (buffer.length < expected_frame_size) {
            if (should_timeout(response_check_start_time)) {
                connection_lookup = false;
                break;
            }

            tcp_client_wait(&g_server->cli, 1000, ev, 1);

            if (ev[0].error && errno != EAGAIN) {
                fprintf(stderr, "Failed to receive Response: %s\n", strerror(errno));
                return -1;
            } else if (ev[0].readable && ev[0].fd == g_server->cli.fd) {
                tcp_client_read(&g_server->cli, &buffer);
            }
        }

        if (should_timeout(response_check_start_time)) {
            connection_lookup = false;
            continue;
        }

        while (buffer_lookup == true) {
            if (should_timeout(response_check_start_time)) {
                connection_lookup = false;
                break;
            }
            frame_status_t response_frame_status = frame_deserialize(buffer.data, buffer.length, &cursor, response_frame_packet, false);

            if (response_frame_status != FRAME_OK) {
                if (response_frame_status == FRAME_INCOMPLETE) {
                    buffer_lookup = false;
                } else if (response_frame_status == FRAME_CONSUMED_BUFFER || response_frame_status == FRAME_ERR_INVALID_CURSOR) {
                    buffer.length = buffer.length - cursor;
                    memmove(buffer.data, buffer.data + cursor, buffer.length);
                    cursor = 0;
                    buffer_lookup = false;
                    memset(response_frame_packet, 0, sizeof(frame_packet_t));
                } else {
                    cursor++;
                }

                continue;
            }

            uint32_t correlation_id = read_u32_be(response_frame_packet->payload.payload);
            if (!is_valid_response(response_frame_packet->payload.type) || response_frame_packet->payload.type != command_type || correlation_id != *g_sequence_number) {
                buffer.length = buffer.length - cursor;
                if (buffer.length > 0) {
                    memmove(buffer.data, buffer.data + cursor, buffer.length);
                } else {
                    buffer_lookup = false;
                }
                cursor = 0;
            } else {
                if (command_type == COMMAND_TYPE_METRIC_RESPONSE) {
                    uint8_t metric_value = metric_discovery(&response_frame_packet->payload);
                    if (!is_valid_metric_id(metric_value)) {
                        errno = EPROTO;
                        return -1;
                    }

                    if (metric_value == METRIC_ID_OBC_TEMPERATURE) {
                        command_temp_payload_t *command_payload = malloc(sizeof(command_temp_payload_t));
                        cmd_status_t cmd_status = command_metric_deserialize_temp_payload(&response_frame_packet->payload, command_payload);
                        if (cmd_status != CMD_OK) {
                            errno = EPROTO;
                            return -1;
                        }
                        fprintf(stdout, "%s: %.2f F\n", command, command_payload->value);
                        free(command_payload);
                    } else if (metric_value == METRIC_ID_BATTERY_VOLTAGE) {
                        command_battery_payload_t *command_payload = malloc(sizeof(command_battery_payload_t));
                        if (command_metric_deserialize_battery_payload(&response_frame_packet->payload, command_payload) != CMD_OK) {
                            errno = EPROTO;
                            return -1;
                        }
                        fprintf(stdout, "%s: %u mV\n", command, command_payload->value);
                        free(command_payload);
                    } else if (metric_value == METRIC_ID_UPTIME) {
                        command_uptime_payload_t *command_payload = malloc(sizeof(command_uptime_payload_t));
                        if (command_metric_deserialize_uptime_payload(&response_frame_packet->payload, command_payload) != CMD_OK) {
                            errno = EPROTO;
                            return -1;
                        }
                        fprintf(stdout, "%s: %u seconds\n", command, command_payload->value);
                        free(command_payload);
                    } else if (metric_value == METRIC_ID_RESET_COUNT) {
                        command_rstcnt_payload_t *command_payload = malloc(sizeof(command_rstcnt_payload_t));
                        if (command_metric_deserialize_rstcnt_payload(&response_frame_packet->payload, command_payload) != CMD_OK) {
                            errno = EPROTO;
                            return -1;
                        }
                        fprintf(stdout, "%s: %u\n", command, command_payload->value);
                        free(command_payload);
                    } else {
                        errno = EPROTO;
                        return -1;
                    }
                } else {
                    fprintf(stdout, "%s: PONG\n", command);
                }
                tcp_read_buffer_destroy(&buffer);
                return 0;
            }
        }
    }

    printf("Failed to send command, Please try again\n");
    tcp_read_buffer_destroy(&buffer);
    return -1;
}