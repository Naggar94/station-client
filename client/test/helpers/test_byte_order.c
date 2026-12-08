#include "test_byte_order.h"
#include "byte_order.h"

#include <stdio.h>
#include <string.h>

static int check_bytes(const char *test_name,
					   const uint8_t *actual,
					   const uint8_t *expected,
					   size_t length) {
	if (memcmp(actual, expected, length) == 0) {
		return 0;
	}

	fprintf(stderr, "FAIL %s: byte sequence differs\n", test_name);
	return 1;
}

static int check_integer(const char *test_name, uint64_t actual, uint64_t expected) {
	if (actual == expected) {
		return 0;
	}

	fprintf(stderr, "FAIL %s: expected 0x%llX, got 0x%llX\n",
			test_name,
			(unsigned long long)expected,
			(unsigned long long)actual);
	return 1;
}

int test_byte_order_writes(void) {
	uint8_t actual[8] = {0};
	int failures = 0;

	static const uint8_t u16_be_expected[] = { 0xA1U, 0xB2U };
	write_u16_be(actual, 0xA1B2U);
	failures += check_bytes("write_u16_be", actual, u16_be_expected, sizeof(u16_be_expected));

	static const uint8_t u32_be_expected[] = { 0x12U, 0x34U, 0x56U, 0x78U };
	write_u32_be(actual, 0x12345678U);
	failures += check_bytes("write_u32_be", actual, u32_be_expected, sizeof(u32_be_expected));

	static const uint8_t u64_be_expected[] = {
		0x01U, 0x23U, 0x45U, 0x67U, 0x89U, 0xABU, 0xCDU, 0xEFU
	};
	write_u64_be(actual, 0x0123456789ABCDEFULL);
	failures += check_bytes("write_u64_be", actual, u64_be_expected, sizeof(u64_be_expected));

	static const uint8_t u16_le_expected[] = { 0xB2U, 0xA1U };
	write_u16_le(actual, 0xA1B2U);
	failures += check_bytes("write_u16_le", actual, u16_le_expected, sizeof(u16_le_expected));

	static const uint8_t u32_le_expected[] = { 0x78U, 0x56U, 0x34U, 0x12U };
	write_u32_le(actual, 0x12345678U);
	failures += check_bytes("write_u32_le", actual, u32_le_expected, sizeof(u32_le_expected));

	static const uint8_t u64_le_expected[] = {
		0xEFU, 0xCDU, 0xABU, 0x89U, 0x67U, 0x45U, 0x23U, 0x01U
	};
	write_u64_le(actual, 0x0123456789ABCDEFULL);
	failures += check_bytes("write_u64_le", actual, u64_le_expected, sizeof(u64_le_expected));

	return failures;
}

int test_byte_order_reads(void) {
	static const uint8_t u16_be_bytes[] = { 0xA1U, 0xB2U };
	static const uint8_t u32_be_bytes[] = { 0x12U, 0x34U, 0x56U, 0x78U };
	static const uint8_t u64_be_bytes[] = {
		0x01U, 0x23U, 0x45U, 0x67U, 0x89U, 0xABU, 0xCDU, 0xEFU
	};
	static const uint8_t u16_le_bytes[] = { 0xB2U, 0xA1U };
	static const uint8_t u32_le_bytes[] = { 0x78U, 0x56U, 0x34U, 0x12U };
	static const uint8_t u64_le_bytes[] = {
		0xEFU, 0xCDU, 0xABU, 0x89U, 0x67U, 0x45U, 0x23U, 0x01U
	};
	int failures = 0;

	failures += check_integer("read_u16_be", read_u16_be(u16_be_bytes), 0xA1B2U);
	failures += check_integer("read_u32_be", read_u32_be(u32_be_bytes), 0x12345678U);
	failures += check_integer("read_u64_be", read_u64_be(u64_be_bytes), 0x0123456789ABCDEFULL);
	failures += check_integer("read_u16_le", read_u16_le(u16_le_bytes), 0xA1B2U);
	failures += check_integer("read_u32_le", read_u32_le(u32_le_bytes), 0x12345678U);
	failures += check_integer("read_u64_le", read_u64_le(u64_le_bytes), 0x0123456789ABCDEFULL);

	return failures;
}

int test_byte_order_float(void) {
	static const uint8_t negative_fraction_le[] = { 0x00U, 0x00U, 0x48U, 0xC1U };
	float actual = read_f32_le(negative_fraction_le);
	if (actual == -12.5f) {
		return 0;
	}

	fprintf(stderr, "FAIL read_f32_le: expected -12.5, got %.9g\n", (double)actual);
	return 1;
}
