#include "test_packet_builder.h"
#include "packet_builder.h"
#include "byte_order.h"

#include <stdio.h>
#include <string.h>

static int expect_frame_status(const char *test_name, int actual, int expected)
{
	if (actual == expected) {
		return 0;
	}

	fprintf(stderr, "FAIL %s: expected status %d, got %d\n", test_name, expected, actual);
	return 1;
}

int test_frame_crc32(void)
{
	static const uint8_t check[] = "123456789";
	uint32_t crc = frame_compute_crc32(check, sizeof(check) - 1U);
	if (crc != 0xCBF43926U) {
		fprintf(stderr, "FAIL frame_compute_crc32: expected 0xCBF43926, got 0x%08X\n", crc);
		return 1;
	}
	if (frame_compute_crc32(NULL, sizeof(check) - 1U) != 0U) {
		fprintf(stderr, "FAIL frame_compute_crc32 null input\n");
		return 1;
	}
	return 0;
}

static int make_ping_command(command_t *command)
{
	static const uint8_t correlation_id[] = { 0x12U, 0x34U, 0x56U, 0x78U };
	return command_init(command, COMMAND_TYPE_PING, correlation_id, sizeof(correlation_id));
}

int test_frame_init_and_serialize(void)
{
	command_t command;
	frame_packet_t packet;
	uint8_t serialized[FRAME_MAX_TOTAL_SIZE] = {0};
	size_t serialized_length = 0U;
	int failures = 0;

	failures += expect_frame_status("ping command init", make_ping_command(&command), CMD_OK);
	failures += expect_frame_status("frame_init", frame_init(&packet, 0x12345678U, 0x0102030405060708ULL, &command), FRAME_OK);
	failures += expect_frame_status("frame_serialize", frame_serialize(&packet, serialized, sizeof(serialized), &serialized_length), FRAME_OK);
	if (packet.magic[0] != FRAME_MAGIC_BYTE_0 || packet.magic[1] != FRAME_MAGIC_BYTE_1 ||
		packet.version != FRAME_PROTOCOL_VERSION || packet.sequence != 0x12345678U ||
		packet.timestamp_ms != 0x0102030405060708ULL || packet.payload_len != CMD_OVERHEAD_SIZE + command.length) {
		fprintf(stderr, "FAIL frame_init fields\n");
		failures++;
	}

	size_t expected_length = FRAME_HEADER_SIZE + CMD_OVERHEAD_SIZE + command.length + FRAME_CRC_SIZE;
	if (serialized_length != expected_length || read_u32_be(&serialized[FRAME_SEQUENCE_INDEX]) != 0x12345678U ||
		read_u64_be(&serialized[FRAME_TIMESTAMP_INDEX]) != 0x0102030405060708ULL ||
		read_u16_be(&serialized[FRAME_PAYLOAD_SIZE_INDEX]) != packet.payload_len ||
		read_u32_be(&serialized[expected_length - FRAME_CRC_SIZE]) != frame_compute_crc32(serialized, expected_length - FRAME_CRC_SIZE)) {
		fprintf(stderr, "FAIL frame_serialize wire fields\n");
		failures++;
	}

	failures += expect_frame_status("frame_serialize small buffer", frame_serialize(&packet, serialized, expected_length - 1U, &serialized_length), FRAME_ERR_BUFFER_TOO_SMALL);
	failures += expect_frame_status("frame_init null packet", frame_init(NULL, 0U, 0U, &command), FRAME_ERR_NULL_PTR);
	failures += expect_frame_status("frame_init null command", frame_init(&packet, 0U, 0U, NULL), FRAME_ERR_NULL_PTR);
	return failures;
}

int test_frame_deserialize(void)
{
	command_t command;
	frame_packet_t source;
	frame_packet_t decoded;
	uint8_t wire[FRAME_MAX_TOTAL_SIZE] = {0};
	uint8_t noise_prefixed[FRAME_MAX_TOTAL_SIZE + 2U] = { 0x00U, 0x11U };
	size_t wire_length = 0U;
	size_t cursor = 0U;
	int failures = 0;

	failures += expect_frame_status("deserialize command init", make_ping_command(&command), CMD_OK);
	failures += expect_frame_status("deserialize frame init", frame_init(&source, 42U, 1700000000123ULL, &command), FRAME_OK);
	failures += expect_frame_status("deserialize frame serialize", frame_serialize(&source, wire, sizeof(wire), &wire_length), FRAME_OK);
	memcpy(&noise_prefixed[2], wire, wire_length);

	failures += expect_frame_status("frame_deserialize", frame_deserialize(noise_prefixed, wire_length + 2U, &cursor, &decoded, false), FRAME_OK);
	if (cursor != wire_length + 2U || decoded.sequence != source.sequence || decoded.timestamp_ms != source.timestamp_ms ||
		decoded.payload.type != command.type || decoded.payload.length != command.length ||
		memcmp(decoded.payload.payload, command.payload, command.length) != 0) {
		fprintf(stderr, "FAIL frame_deserialize round trip\n");
		failures++;
	}

	cursor = 0U;
	failures += expect_frame_status("frame_deserialize incomplete", frame_deserialize(wire, wire_length - 1U, &cursor, &decoded, false), FRAME_INCOMPLETE);
	cursor = wire_length + 1U;
	failures += expect_frame_status("frame_deserialize invalid cursor", frame_deserialize(wire, wire_length, &cursor, &decoded, false), FRAME_ERR_INVALID_CURSOR);
	failures += expect_frame_status("frame_deserialize null input", frame_deserialize(NULL, wire_length, &cursor, &decoded, false), FRAME_ERR_NULL_PTR);
	return failures;
}

int test_frame_errors(void)
{
	command_t command;
	frame_packet_t packet;
	uint8_t wire[FRAME_MAX_TOTAL_SIZE] = {0};
	size_t wire_length = 0U;
	size_t cursor = 0U;

	if (make_ping_command(&command) != CMD_OK || frame_init(&packet, 1U, 2U, &command) != FRAME_OK ||
		frame_serialize(&packet, wire, sizeof(wire), &wire_length) != FRAME_OK) {
		fprintf(stderr, "FAIL frame error test setup\n");
		return 1;
	}

	wire[wire_length - 1U] ^= 0x01U;
	if (frame_deserialize(wire, wire_length, &cursor, &packet, false) != FRAME_ERR_CHECKSUM) {
		fprintf(stderr, "FAIL frame_deserialize checksum validation\n");
		return 1;
	}
	return 0;
}
