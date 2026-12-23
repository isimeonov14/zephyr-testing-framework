/** @file
 * @brief Unity examples: test pure functions, without mocks.
 */
#include <errno.h>
#include <stdint.h>
#include <string.h>

#include <imu.h>
#include <imu_packet.h>
#include <unity.h>

/** @brief Compare return values and strings for a table of inputs. */
void test_formats_signed_micro_units(void)
{
	static const struct {
		int32_t input;
		const char *expected;
	} cases[] = {
		{0, "0.000000"},
		{-1, "-0.000001"},
		{9810000, "9.810000"},
		{INT32_MAX, "2147.483647"},
		{INT32_MIN, "-2147.483648"},
	};
	char output[IMU_FORMAT_MICRO_SIZE];

	for (size_t i = 0; i < ARRAY_SIZE(cases); ++i) {
		TEST_ASSERT_EQUAL_INT(0, imu_format_micro(cases[i].input, output, sizeof(output)));
		TEST_ASSERT_EQUAL_STRING(cases[i].expected, output);
	}
}

/** @brief Compare memory to prove that a failed call writes nothing. */
void test_short_buffer_is_left_unchanged(void)
{
	char output[] = "unchanged";
	const char before[] = "unchanged";

	TEST_ASSERT_EQUAL_INT(-ENOSPC, imu_format_micro(INT32_MIN, output, sizeof(output)));
	TEST_ASSERT_EQUAL_MEMORY(before, output, sizeof(output));
}

/** @brief Check invalid arguments. */
void test_rejects_missing_buffer(void)
{
	char output[IMU_FORMAT_MICRO_SIZE];

	TEST_ASSERT_EQUAL_INT(-EINVAL, imu_format_micro(0, NULL, sizeof(output)));
	TEST_ASSERT_EQUAL_INT(-EINVAL, imu_format_micro(0, output, 0));
}

/** @brief Compare arrays: the byte layout must match what the other device expects. */
void test_packet_has_a_fixed_byte_layout(void)
{
	const struct imu_packet packet = {
		.sequence = 0x04030201,
		.sample = {.accel_u_ms2 = {1, -1, 0}, .gyro_u_radps = {0, 0, INT32_MIN}},
	};
	const uint8_t expected[IMU_PACKET_SIZE] = {
		0x01, 0x02, 0x03, 0x04,
		0x01, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80,
	};
	uint8_t bytes[IMU_PACKET_SIZE];
	struct imu_packet decoded;

	imu_packet_encode(&packet, bytes);
	TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, bytes, sizeof(bytes));

	TEST_ASSERT_EQUAL_INT(0, imu_packet_decode(&decoded, bytes, sizeof(bytes)));
	TEST_ASSERT_EQUAL_MEMORY(&packet, &decoded, sizeof(packet));
	TEST_ASSERT_EQUAL_INT(-EINVAL, imu_packet_decode(&decoded, bytes, sizeof(bytes) - 1));
}
