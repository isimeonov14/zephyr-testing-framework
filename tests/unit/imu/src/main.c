/** @file
 * @brief Unity example: test a pure function, without mocks.
 */
#include <errno.h>
#include <stdint.h>
#include <string.h>

#include <imu.h>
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
