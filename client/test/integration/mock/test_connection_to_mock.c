#include "test_connection_to_mock.h"
#include "app_config.h"
#include "ack_server.h"
#include "byte_order.h"
#include "command_server.h"
#include "connect_server.h"
#include "response_server.h"

#include <stdio.h>
#include <string.h>

static server_conn_t mock_servers[] = {
	{ "TEST_GROUND_STATION_COMMAND", GROUND_STATION_HOST, COMMAND_PORT, false, true, { -1, -1 } },
	{ "TEST_GROUND_STATION_ACK", GROUND_STATION_HOST, ACK_PORT, true, false, { -1, -1 } },
	{ "TEST_GROUND_STATION_RESPONSE", GROUND_STATION_HOST, RESPONSE_PORT, true, false, { -1, -1 } }
};

static tcp_send_state_t command_send_state = { NULL, 0U, 0U };
static uint32_t next_sequence_number = 1U;

static int send_and_check_response(const char *command, metric_id_t metric_id)
{
	uint32_t sequence_number = next_sequence_number++;
	uint8_t request_frame[FRAME_MAX_TOTAL_SIZE] = {0};
	size_t request_frame_length = 0U;

	int clear_status = clear_socket_buffer(&mock_servers[2].cli);
	if (clear_status != 0) {
		fprintf(stderr, "FAIL %s: could not clear pending response data\n", command);
		return 1;
	}

	frame_status_t frame_status = choose_frame(
		command,
		sequence_number,
		sequence_number,
		metric_id,
		request_frame,
		sizeof(request_frame),
		&request_frame_length
	);
	if (frame_status != FRAME_OK) {
		fprintf(stderr, "FAIL %s: could not compose request frame (%d)\n", command, frame_status);
		return 1;
	}

	if (create_request(request_frame, &request_frame_length,
					   &mock_servers[0], &command_send_state) != 0) {
		fprintf(stderr, "FAIL %s: could not send request\n", command);
		return 1;
	}

	frame_packet_t ack_packet;
	if (check_ack_connection(&ack_packet, &mock_servers[1], &sequence_number) != 0) {
		fprintf(stderr, "FAIL %s: ACK validation failed\n", command);
		return 1;
	}
	if (ack_packet.sequence != sequence_number) {
		fprintf(stderr, "FAIL %s: ACK sequence mismatch\n", command);
		return 1;
	}

	frame_packet_t response_packet;
	if (check_response_connection(command, &response_packet,
								  &mock_servers[2], &sequence_number) != 0) {
		fprintf(stderr, "FAIL %s: response validation failed\n", command);
		return 1;
	}

	command_type_t expected_response_type = get_response_from_command(command);
	if (response_packet.sequence != sequence_number ||
		response_packet.payload.type != expected_response_type ||
		response_packet.payload.length < sizeof(uint32_t) ||
		read_u32_be(response_packet.payload.payload) != sequence_number) {
		fprintf(stderr, "FAIL %s: response sequence, type, or correlation ID mismatch\n", command);
		return 1;
	}

	if (expected_response_type == COMMAND_TYPE_METRIC_RESPONSE &&
		(response_packet.payload.length < 5U || response_packet.payload.payload[4] != (uint8_t)metric_id)) {
		fprintf(stderr, "FAIL %s: response metric ID mismatch\n", command);
		return 1;
	}

	printf("PASS mock integration: %s\n", command);
	return 0;
}

int send_ping(void)
{
	return send_and_check_response(CMD_PING, (metric_id_t)0U);

}
int send_temp_metric(void)
{
	return send_and_check_response(CMD_TEMP, METRIC_ID_OBC_TEMPERATURE);
    
}
int send_battery_metric(void)
{
	return send_and_check_response(CMD_BATTERY, METRIC_ID_BATTERY_VOLTAGE);
    
}
int send_uptime_metric(void)
{
	return send_and_check_response(CMD_UPTIME, METRIC_ID_UPTIME);
    
}
int send_rstcnt_metric(void)
{
	return send_and_check_response(CMD_RESET_COUNT, METRIC_ID_RESET_COUNT);
}

int test_connection_to_mock(void)
{
	int failures = 0;
	size_t connected_servers = 0U;

	for (size_t i = 0U; i < sizeof(mock_servers) / sizeof(mock_servers[0]); i++) {
		if (server_up(&mock_servers[i]) != 0) {
			fprintf(stderr, "FAIL mock integration: could not connect all servers\n");
			failures++;
			goto cleanup;
		}
		connected_servers++;
	}

	failures += send_ping();
	failures += send_temp_metric();
	failures += send_battery_metric();
	failures += send_uptime_metric();
	failures += send_rstcnt_metric();

cleanup:
	for (size_t i = 0U; i < connected_servers; i++) {
		tcp_client_destroy(&mock_servers[i].cli);
	}
	if (failures == 0) {
		printf("Mock integration tests passed\n");
	}
	return failures;
    
}