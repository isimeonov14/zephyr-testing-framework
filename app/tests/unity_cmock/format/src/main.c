/** @file
 * @brief First Unity examples: exercise the real formatter without mocks.
 */
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <imu.h>
#include <unity.h>

void setUp(void)
{
}

void tearDown(void)
{
}

/** @brief Integer status and string assertions for one ordinary sample. */
void test_positive_value_has_six_decimal_places(void)
{
	char output[IMU_FORMAT_MICRO_SIZE];

	TEST_ASSERT_EQUAL_INT(0, imu_format_micro(9810000, output, sizeof(output)));
	TEST_ASSERT_EQUAL_STRING("9.810000", output);
}

/** @brief A table exercises sign handling, tiny fractions, and int32 limits. */
void test_signed_values_and_integer_limits(void)
{
	static const struct {
		int32_t input;
		const char *expected;
	} cases[] = {
		{0, "0.000000"},
		{1, "0.000001"},
		{-1, "-0.000001"},
		{-1234567, "-1.234567"},
		{INT32_MAX, "2147.483647"},
		{INT32_MIN, "-2147.483648"},
	};
	char output[IMU_FORMAT_MICRO_SIZE];

	for (size_t i = 0; i < ARRAY_SIZE(cases); ++i) {
		TEST_ASSERT_EQUAL_INT(0, imu_format_micro(cases[i].input, output,
							sizeof(output)));
		TEST_ASSERT_EQUAL_STRING(cases[i].expected, output);
	}
}

/** @brief The smallest sufficient buffer includes the terminating NUL. */
void test_exact_capacity_keeps_adjacent_byte_unchanged(void)
{
	char output[10];

	memset(output, '#', sizeof(output));
	TEST_ASSERT_EQUAL_INT(0, imu_format_micro(0, output, 9));
	TEST_ASSERT_EQUAL_STRING("0.000000", output);
	TEST_ASSERT_EQUAL_CHAR('#', output[9]);
}

/** @brief Failed formatting must not leave a partial string in the buffer. */
void test_short_buffer_is_unchanged(void)
{
	char output[IMU_FORMAT_MICRO_SIZE];
	char before[IMU_FORMAT_MICRO_SIZE];

	memset(output, '#', sizeof(output));
	memcpy(before, output, sizeof(before));
	TEST_ASSERT_EQUAL_INT(-ENOSPC, imu_format_micro(INT32_MIN, output,
						      sizeof(output) - 1));
	TEST_ASSERT_EQUAL_MEMORY(before, output, sizeof(output));
}

/** @brief Invalid output arguments are rejected before any write. */
void test_invalid_output_arguments(void)
{
	char output = '#';

	TEST_ASSERT_EQUAL_INT(-EINVAL, imu_format_micro(0, NULL, 10));
	TEST_ASSERT_EQUAL_INT(-EINVAL, imu_format_micro(0, &output, 0));
	TEST_ASSERT_EQUAL_CHAR('#', output);
}

extern int unity_main(void);

int main(void)
{
	return unity_main();
}
