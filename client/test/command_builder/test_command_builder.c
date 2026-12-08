#include "test_command_builder.h"
#include "command_builder.h"

#include <stdio.h>
#include <string.h>

static int expect_status(const char *test_name, int actual, int expected)
{
	if (actual == expected) {
		return 0;
	}

	fprintf(stderr, "FAIL %s: expected status %d, got %d\n", test_name, expected, actual);
	return 1;
}

static int expect_bytes(const char *test_name,
						const uint8_t *actual,
						const uint8_t *expected,
						size_t length)
{
	if (memcmp(actual, expected, length) == 0) {
		return 0;
	}

	fprintf(stderr, "FAIL %s: serialized bytes differ\n", test_name);
	return 1;
}

int test_command_helpers(void)
{
	int failures = 0;
	failures += cmd_calculate_checksum(COMMAND_TYPE_PING, 0U, NULL) != COMMAND_TYPE_PING;
	failures += cmd_is_valid_type(COMMAND_TYPE_PING) != true;
	failures += cmd_is_valid_type(0x7FU) != false;
	failures += is_valid_response(COMMAND_TYPE_METRIC_RESPONSE) != true;
	failures += is_valid_response(COMMAND_TYPE_GET_METRIC) != false;
	failures += get_request_from_command(CMD_PING) != COMMAND_TYPE_PING;
	failures += get_request_from_command(CMD_TEMP) != COMMAND_TYPE_GET_METRIC;
	failures += get_response_from_command(CMD_PING) != COMMAND_TYPE_PONG;
	failures += get_response_from_command(CMD_BATTERY) != COMMAND_TYPE_METRIC_RESPONSE;
	failures += get_expected_frame_size(CMD_PING) != PONG_FRAME_SIZE;
	failures += get_expected_frame_size(CMD_RESET_COUNT) != RSTCNT_FRAME_SIZE;
	if (failures != 0) {
		fprintf(stderr, "FAIL command helper tests: %d assertion(s) failed\n", failures);
	}
	return failures;
}

int test_command_init(void)
{
	command_t command;
	const uint8_t payload[] = { 0x01U, 0x02U, 0x03U };
	uint8_t oversized_payload[CMD_MAX_PAYLOAD_LEN + 1U] = {0};
	int failures = 0;

	failures += expect_status("command_init valid", command_init(&command, COMMAND_TYPE_PING, payload, sizeof(payload)), CMD_OK);
	if (command.sync != CMD_SYNC_BYTE || command.type != COMMAND_TYPE_PING ||
		command.length != sizeof(payload) || memcmp(command.payload, payload, sizeof(payload)) != 0 ||
		command.checksum != cmd_calculate_checksum(COMMAND_TYPE_PING, sizeof(payload), payload)) {
		fprintf(stderr, "FAIL command_init: fields or checksum do not match\n");
		failures++;
	}

	failures += expect_status("command_init null command", command_init(NULL, COMMAND_TYPE_PING, NULL, 0U), CMD_ERR_NULL_PTR);
	failures += expect_status("command_init invalid type", command_init(&command, (command_type_t)0x7FU, NULL, 0U), CMD_ERR_INVALID_TYPE);
	failures += expect_status("command_init null payload", command_init(&command, COMMAND_TYPE_PING, NULL, 1U), CMD_ERR_NULL_PTR);
	failures += expect_status("command_init oversized payload", command_init(&command, COMMAND_TYPE_PING, oversized_payload, sizeof(oversized_payload)), CMD_ERR_INVALID_LENGTH);
	return failures;
}

int test_command_serialize(void)
{
	command_t command;
	const uint8_t payload[] = { 0xA1U, 0xB2U };
	uint8_t output[CMD_OVERHEAD_SIZE + sizeof(payload)] = {0};
	static const uint8_t expected[] = { CMD_SYNC_BYTE, COMMAND_TYPE_PONG, 0x02U, 0xA1U, 0xB2U, 0xD6U };
	size_t written = 0U;
	int failures = 0;

	failures += expect_status("command serialize init", command_init(&command, COMMAND_TYPE_PONG, payload, sizeof(payload)), CMD_OK);
	failures += expect_status("command_serialize", command_serialize(&command, output, sizeof(output), &written), CMD_OK);
	failures += expect_bytes("command_serialize bytes", output, expected, sizeof(expected));
	if (written != sizeof(expected)) {
		fprintf(stderr, "FAIL command_serialize length: expected %zu, got %zu\n", sizeof(expected), written);
		failures++;
	}

	failures += expect_status("command_serialize small buffer", command_serialize(&command, output, sizeof(output) - 1U, &written), CMD_ERR_BUFFER_TOO_SMALL);
	failures += expect_status("command_serialize null command", command_serialize(NULL, output, sizeof(output), &written), CMD_ERR_NULL_PTR);
	failures += expect_status("command_serialize null buffer", command_serialize(&command, NULL, sizeof(output), &written), CMD_ERR_NULL_PTR);
	return failures;
}

int test_command_deserialize(void)
{
	command_t source;
	command_t decoded;
	const uint8_t payload[] = { 0x11U, 0x22U, 0x33U };
	uint8_t wire[CMD_OVERHEAD_SIZE + sizeof(payload)] = {0};
	uint8_t noisy_wire[sizeof(wire) + 2U] = { 0x00U, 0x55U };
	size_t written = 0U;
	size_t cursor = 0U;
	int failures = 0;

	failures += expect_status("deserialize source init", command_init(&source, COMMAND_TYPE_PING, payload, sizeof(payload)), CMD_OK);
	failures += expect_status("deserialize source serialize", command_serialize(&source, wire, sizeof(wire), &written), CMD_OK);
	memcpy(&noisy_wire[2], wire, sizeof(wire));

	failures += expect_status("command_deserialize", command_deserialize(noisy_wire, sizeof(noisy_wire), &cursor, &decoded), CMD_OK);
	if (cursor != sizeof(noisy_wire) || decoded.type != source.type || decoded.length != source.length ||
		memcmp(decoded.payload, source.payload, source.length) != 0 || decoded.checksum != source.checksum) {
		fprintf(stderr, "FAIL command_deserialize: decoded fields or cursor differ\n");
		failures++;
	}

	cursor = 0U;
	failures += expect_status("command_deserialize incomplete", command_deserialize(wire, sizeof(wire) - 1U, &cursor, &decoded), CMD_INCOMPLETE);
	cursor = sizeof(wire) + 1U;
	failures += expect_status("command_deserialize invalid cursor", command_deserialize(wire, sizeof(wire), &cursor, &decoded), CMD_ERR_INVALID_CURSOR);
	wire[sizeof(wire) - 1U] ^= 0x01U;
	cursor = 0U;
	failures += expect_status("command_deserialize checksum", command_deserialize(wire, sizeof(wire), &cursor, &decoded), CMD_ERR_CHECKSUM);
	failures += expect_status("command_deserialize null input", command_deserialize(NULL, sizeof(wire), &cursor, &decoded), CMD_ERR_NULL_PTR);
	return failures;
}

int test_command_metric_value(void)
{
	static const uint8_t temp_bytes[] = { 0x12U, 0x34U, 0x56U, 0x78U, METRIC_ID_OBC_TEMPERATURE, 0x00U, 0x00U, 0x48U, 0xC1U };
	static const uint8_t battery_bytes[] = { 0x12U, 0x34U, 0x56U, 0x78U, METRIC_ID_BATTERY_VOLTAGE, 0x34U, 0x12U };
	static const uint8_t uptime_bytes[] = { 0x12U, 0x34U, 0x56U, 0x78U, METRIC_ID_UPTIME, 0x78U, 0x56U, 0x34U, 0x12U };
	static const uint8_t reset_bytes[] = { 0x12U, 0x34U, 0x56U, 0x78U, METRIC_ID_RESET_COUNT, 0xABU, 0xCDU };
	command_t command;
	int failures = 0;

	failures += expect_status("metric temp command init", command_init(&command, COMMAND_TYPE_METRIC_RESPONSE, temp_bytes, sizeof(temp_bytes)), CMD_OK);
	if (metric_discovery(&command) != METRIC_ID_OBC_TEMPERATURE) {
		fprintf(stderr, "FAIL metric_discovery temperature ID\n");
		failures++;
	}
	failures += expect_status("validate temp payload", validate_metric_payload(&command, METRIC_ID_OBC_TEMPERATURE, CMD_RESPONSE_TEMP_PAYLOAD_SIZE), CMD_OK);
	if (validate_metric_payload(&command, METRIC_ID_BATTERY_VOLTAGE, CMD_RESPONSE_TEMP_PAYLOAD_SIZE) != CMD_ERR_INVALID_METRIC) {
		fprintf(stderr, "FAIL validate_metric_payload metric mismatch\n");
		failures++;
	}
	if (validate_metric_payload(&command, METRIC_ID_OBC_TEMPERATURE, CMD_RESPONSE_TEMP_PAYLOAD_SIZE - 1U) != CMD_ERR_INVALID_LENGTH) {
		fprintf(stderr, "FAIL validate_metric_payload length mismatch\n");
		failures++;
	}
	if (validate_metric_payload(NULL, METRIC_ID_OBC_TEMPERATURE, CMD_RESPONSE_TEMP_PAYLOAD_SIZE) != CMD_ERR_NULL_PTR) {
		fprintf(stderr, "FAIL validate_metric_payload null command\n");
		failures++;
	}
	if (command_init(&command, COMMAND_TYPE_PING, temp_bytes, sizeof(temp_bytes)) != CMD_OK ||
		validate_metric_payload(&command, METRIC_ID_OBC_TEMPERATURE, CMD_RESPONSE_TEMP_PAYLOAD_SIZE) != CMD_ERR_INVALID_TYPE) {
		fprintf(stderr, "FAIL validate_metric_payload command type mismatch\n");
		failures++;
	}

	command_temp_payload_t temp_payload;
	failures += expect_status("temp parser null command", command_metric_deserialize_temp_payload(NULL, &temp_payload), CMD_ERR_NULL_PTR);
	failures += expect_status("battery parser null command", command_metric_deserialize_battery_payload(NULL, &(command_battery_payload_t){0}), CMD_ERR_NULL_PTR);
	failures += expect_status("uptime parser null command", command_metric_deserialize_uptime_payload(NULL, &(command_uptime_payload_t){0}), CMD_ERR_NULL_PTR);
	failures += expect_status("reset parser null command", command_metric_deserialize_rstcnt_payload(NULL, &(command_rstcnt_payload_t){0}), CMD_ERR_NULL_PTR);

	failures += expect_status("metric temp command init", command_init(&command, COMMAND_TYPE_METRIC_RESPONSE, temp_bytes, sizeof(temp_bytes)), CMD_OK);
	failures += expect_status("parse temp payload", command_metric_deserialize_temp_payload(&command, &temp_payload), CMD_OK);
	if (temp_payload.correlation_id != 0x12345678U || temp_payload.metric_id != METRIC_ID_OBC_TEMPERATURE || temp_payload.value != -12.5f) {
		fprintf(stderr, "FAIL parsed temperature payload fields\n");
		failures++;
	}

	failures += expect_status("metric battery command init", command_init(&command, COMMAND_TYPE_METRIC_RESPONSE, battery_bytes, sizeof(battery_bytes)), CMD_OK);
	if (metric_discovery(&command) != METRIC_ID_BATTERY_VOLTAGE) {
		fprintf(stderr, "FAIL metric_discovery battery ID\n");
		failures++;
	}
	command_battery_payload_t battery_payload;
	failures += expect_status("parse battery payload", command_metric_deserialize_battery_payload(&command, &battery_payload), CMD_OK);
	if (battery_payload.correlation_id != 0x12345678U || battery_payload.metric_id != METRIC_ID_BATTERY_VOLTAGE || battery_payload.value != 0x1234U) {
		fprintf(stderr, "FAIL parsed battery payload fields\n");
		failures++;
	}

	failures += expect_status("metric uptime command init", command_init(&command, COMMAND_TYPE_METRIC_RESPONSE, uptime_bytes, sizeof(uptime_bytes)), CMD_OK);
	if (metric_discovery(&command) != METRIC_ID_UPTIME) {
		fprintf(stderr, "FAIL metric_discovery uptime ID\n");
		failures++;
	}
	command_uptime_payload_t uptime_payload;
	failures += expect_status("parse uptime payload", command_metric_deserialize_uptime_payload(&command, &uptime_payload), CMD_OK);
	if (uptime_payload.correlation_id != 0x12345678U || uptime_payload.metric_id != METRIC_ID_UPTIME || uptime_payload.value != 0x12345678U) {
		fprintf(stderr, "FAIL parsed uptime payload fields\n");
		failures++;
	}

	failures += expect_status("metric reset command init", command_init(&command, COMMAND_TYPE_METRIC_RESPONSE, reset_bytes, sizeof(reset_bytes)), CMD_OK);
	if (metric_discovery(&command) != METRIC_ID_RESET_COUNT) {
		fprintf(stderr, "FAIL metric_discovery reset ID\n");
		failures++;
	}
	command_rstcnt_payload_t reset_payload;
	failures += expect_status("parse reset payload", command_metric_deserialize_rstcnt_payload(&command, &reset_payload), CMD_OK);
	if (reset_payload.correlation_id != 0x12345678U || reset_payload.metric_id != METRIC_ID_RESET_COUNT || reset_payload.value != 0xCDABU) {
		fprintf(stderr, "FAIL parsed reset payload fields\n");
		failures++;
	}

	failures += expect_status("parser rejects wrong type", command_init(&command, COMMAND_TYPE_PING, temp_bytes, sizeof(temp_bytes)), CMD_OK);
	failures += expect_status("temp parser wrong command type", command_metric_deserialize_temp_payload(&command, &temp_payload), CMD_ERR_INVALID_TYPE);
	failures += expect_status("parser null command", command_metric_deserialize_temp_payload(NULL, &temp_payload), CMD_ERR_NULL_PTR);

	failures += expect_status("parser invalid metric init", command_init(&command, COMMAND_TYPE_METRIC_RESPONSE, battery_bytes, sizeof(battery_bytes)), CMD_OK);
	failures += expect_status("parse battery payload", command_metric_deserialize_battery_payload(&command, &battery_payload), CMD_OK);
	failures += expect_status("reset parser wrong metric", command_metric_deserialize_rstcnt_payload(&command, &reset_payload), CMD_ERR_INVALID_METRIC);

	failures += expect_status("parser invalid length init", command_init(&command, COMMAND_TYPE_METRIC_RESPONSE, temp_bytes, sizeof(temp_bytes) - 1U), CMD_OK);
	failures += expect_status("uptime parser wrong length", command_metric_deserialize_uptime_payload(&command, &uptime_payload), CMD_ERR_INVALID_LENGTH);

	return failures;
}
