/** @file
 * @brief Direct Zephyr API mocks, output-buffer injection, and application policy tests.
 *
 * The generated runner resets and verifies all three mocks around every test.
 * Private helpers are visible by including application.c in this test translation
 * unit. This is intentionally a white-box suite: production visibility is unchanged.
 */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <unity.h>
#include <zephyr/sys/printk.h>

/* Keep these includes here: the Unity runner discovers mocks from this file. */
#include "zephyr/cmock_device.h"
#include "zephyr/drivers/cmock_i2c.h"
#include "cmock_imu.h"

static void capture_printk(const char *format, ...);

/* Capture only application output; the Unity runner still uses its real console. */
#define printk capture_printk
#include "../../../../src/application.c"
#undef printk

static char console_output[2048];
static size_t console_length;
static bool console_overflow;
static struct imu_context *initialized_context;
static unsigned int init_calls;
static unsigned int read_calls;

static const struct imu_sample example_sample = {
	.accel_u_ms2 = {1000000, -2000000, 3000000},
	.gyro_u_radps = {-4000000, 5000000, -6000000},
};

/** @brief Bounded output capture; overflow is checked by tearDown(). */
static void capture_printk(const char *format, ...)
{
	va_list args;
	int written;
	size_t remaining = sizeof(console_output) - console_length;

	va_start(args, format);
	written = vsnprintf(console_output + console_length, remaining, format, args);
	va_end(args);
	if (written < 0 || (size_t)written >= remaining) {
		console_overflow = true;
		return;
	}
	console_length += (size_t)written;
}

/** @brief Expect the exact bus descriptor/register and supply one output byte. */
static void expect_identity(uint8_t *value, int result)
{
	__cmock_device_is_ready_ExpectAndReturn(imu_device, true);
	__cmock_i2c_is_ready_dt_ExpectAndReturn(&imu_bus, true);
	__cmock_i2c_reg_read_byte_dt_ExpectAndReturn(&imu_bus, 0x0f, NULL, result);
	/* The application owns a stack buffer; its address is not part of the contract. */
	__cmock_i2c_reg_read_byte_dt_IgnoreArg_value();
	if (result == 0) {
		__cmock_i2c_reg_read_byte_dt_ReturnThruPtr_value(value);
	}
}

/** @brief Expect initialization without depending on the stack context address. */
static void expect_init(int result)
{
	__cmock_imu_init_ExpectAndReturn(NULL, imu_device, result);
	__cmock_imu_init_IgnoreArg_context();
}

/** @brief Supply formatter output while checking the input and buffer capacity. */
static void expect_format(int32_t value, char *text)
{
	__cmock_imu_format_micro_ExpectAndReturn(value, NULL, IMU_FORMAT_MICRO_SIZE, 0);
	__cmock_imu_format_micro_IgnoreArg_out();
	__cmock_imu_format_micro_ReturnArrayThruPtr_out(text, strlen(text) + 1);
}

/** @brief Six expectations preserve order within the formatter's call queue. */
static void expect_sample_format(void)
{
	expect_format(1000000, "1.000000");
	expect_format(-4000000, "-4.000000");
	expect_format(-2000000, "-2.000000");
	expect_format(5000000, "5.000000");
	expect_format(3000000, "3.000000");
	expect_format(-6000000, "-6.000000");
}

static unsigned int count_output(const char *text)
{
	unsigned int count = 0;
	const char *cursor = console_output;

	while ((cursor = strstr(cursor, text)) != NULL) {
		++count;
		cursor += strlen(text);
	}
	return count;
}

/** @brief Callback validates initialization and remembers the caller-owned context. */
static int initialize_callback(struct imu_context *context, const struct device *device,
			       int call_index)
{
	TEST_ASSERT_EQUAL_INT(0, call_index);
	TEST_ASSERT_NOT_NULL(context);
	TEST_ASSERT_FALSE(context->initialized);
	TEST_ASSERT_EQUAL_PTR(imu_device, device);
	initialized_context = context;
	++init_calls;
	return 0;
}

/** @brief Two errors, one success, then three errors prove the counter resets. */
static int read_sequence_callback(struct imu_context *context, struct imu_sample *sample,
				  int call_index)
{
	static const int results[] = {-EIO, -EIO, 0, -EIO, -EIO, -ETIMEDOUT};

	TEST_ASSERT_EQUAL_UINT(1, init_calls);
	TEST_ASSERT_EQUAL_PTR(initialized_context, context);
	TEST_ASSERT_NOT_NULL(sample);
	TEST_ASSERT_LESS_THAN(ARRAY_SIZE(results), (unsigned int)call_index);
	++read_calls;
	if (results[call_index] == 0) {
		*sample = example_sample;
	}
	return results[call_index];
}

void setUp(void)
{
	memset(console_output, 0, sizeof(console_output));
	console_length = 0;
	console_overflow = false;
	initialized_context = NULL;
	init_calls = 0;
	read_calls = 0;
}

void tearDown(void)
{
	TEST_ASSERT_FALSE_MESSAGE(console_overflow, "Application console capture overflowed");
}

/** @brief NULL is rejected without any readiness checks or I2C access. */
void test_identity_rejects_null_output(void)
{
	TEST_ASSERT_EQUAL_INT(-EINVAL, check_identity(NULL));
}

/** @brief An unavailable sensor stops the sequence before touching its bus. */
void test_identity_rejects_unready_sensor(void)
{
	uint8_t identity = 0xaa;

	__cmock_device_is_ready_ExpectAndReturn(imu_device, false);
	TEST_ASSERT_EQUAL_INT(-ENODEV, check_identity(&identity));
	TEST_ASSERT_EQUAL_HEX8(0xaa, identity);
}

/** @brief An unavailable bus prevents a register read. */
void test_identity_rejects_unready_bus(void)
{
	uint8_t identity = 0xaa;

	__cmock_device_is_ready_ExpectAndReturn(imu_device, true);
	__cmock_i2c_is_ready_dt_ExpectAndReturn(&imu_bus, false);
	TEST_ASSERT_EQUAL_INT(-ENODEV, check_identity(&identity));
	TEST_ASSERT_EQUAL_HEX8(0xaa, identity);
}

/** @brief Inject an I2C failure; errno propagates and the output is unchanged. */
void test_identity_propagates_i2c_error(void)
{
	uint8_t identity = 0xaa;

	expect_identity(NULL, -EIO);
	TEST_ASSERT_EQUAL_INT(-EIO, check_identity(&identity));
	TEST_ASSERT_EQUAL_HEX8(0xaa, identity);
}

/** @brief ReturnThruPtr supplies the correct WHO_AM_I byte without hardware. */
void test_identity_accepts_expected_register_value(void)
{
	uint8_t supplied = 0x6c;
	uint8_t identity = 0;

	TEST_ASSERT_EQUAL_HEX16(0x6a, imu_bus.addr);
	TEST_ASSERT_EQUAL_PTR(DEVICE_DT_GET(DT_NODELABEL(i2c0)), imu_bus.bus);
	expect_identity(&supplied, 0);
	TEST_ASSERT_EQUAL_INT(0, check_identity(&identity));
	TEST_ASSERT_EQUAL_HEX8(0x6c, identity);
}

/** @brief A successful transaction can still identify the wrong sensor. */
void test_identity_rejects_unexpected_register_value(void)
{
	uint8_t supplied = 0x00;
	uint8_t identity = 0xaa;

	expect_identity(&supplied, 0);
	TEST_ASSERT_EQUAL_INT(-ENODEV, check_identity(&identity));
	TEST_ASSERT_EQUAL_HEX8(0x00, identity);
}

/** @brief Invalid sample input makes no formatter calls and prints nothing. */
void test_print_rejects_null_sample(void)
{
	TEST_ASSERT_EQUAL_INT(-EINVAL, print_sample(NULL));
	TEST_ASSERT_EQUAL_STRING("", console_output);
}

/** @brief Inject six strings and verify their axes and exact console protocol. */
void test_print_preserves_axis_order_and_success_marker(void)
{
	expect_sample_format();
	TEST_ASSERT_EQUAL_INT(0, print_sample(&example_sample));
	TEST_ASSERT_EQUAL_STRING("accel: 1.000000 -2.000000 3.000000\n"
				 "gyro : -4.000000 5.000000 -6.000000\n"
				 "IMU_SAMPLE_OK\n", console_output);
}

/** @brief The first formatting failure stops further calls and suppresses output. */
void test_print_stops_on_acceleration_format_error(void)
{
	__cmock_imu_format_micro_ExpectAndReturn(1000000, NULL, IMU_FORMAT_MICRO_SIZE,
					       -ENOSPC);
	__cmock_imu_format_micro_IgnoreArg_out();
	TEST_ASSERT_EQUAL_INT(-ENOSPC, print_sample(&example_sample));
	TEST_ASSERT_EQUAL_STRING("", console_output);
}

/** @brief Even after formatting acceleration, a gyro error emits no partial sample. */
void test_print_stops_on_gyro_format_error(void)
{
	expect_format(1000000, "1.000000");
	__cmock_imu_format_micro_ExpectAndReturn(-4000000, NULL, IMU_FORMAT_MICRO_SIZE,
					       -ENOSPC);
	__cmock_imu_format_micro_IgnoreArg_out();
	TEST_ASSERT_EQUAL_INT(-ENOSPC, print_sample(&example_sample));
	TEST_ASSERT_EQUAL_STRING("", console_output);
}

/** @brief Failed identity prevents initialization and all sampling calls. */
void test_run_stops_after_identity_failure(void)
{
	expect_identity(NULL, -EIO);
	TEST_ASSERT_EQUAL_INT(-EIO, app_run());
	TEST_ASSERT_NOT_NULL(strstr(console_output, "IMU_IDENTITY_FAIL rc="));
	TEST_ASSERT_NULL(strstr(console_output, "IMU_INIT_OK"));
}

/** @brief The module's initialization error is returned without sampling. */
void test_run_stops_after_initialization_failure(void)
{
	uint8_t supplied = 0x6c;

	expect_identity(&supplied, 0);
	expect_init(-EINVAL);
	TEST_ASSERT_EQUAL_INT(-EINVAL, app_run());
	TEST_ASSERT_NOT_NULL(strstr(console_output, "IMU_INIT_FAIL rc="));
	TEST_ASSERT_NULL(strstr(console_output, "IMU_INIT_OK"));
}

/** @brief Exactly three consecutive failures stop the loop with the last errno. */
void test_run_stops_at_consecutive_failure_limit(void)
{
	uint8_t supplied = 0x6c;

	expect_identity(&supplied, 0);
	expect_init(0);
	__cmock_imu_read_ExpectAnyArgsAndReturn(-EIO);
	__cmock_imu_read_ExpectAnyArgsAndReturn(-EIO);
	__cmock_imu_read_ExpectAnyArgsAndReturn(-ETIMEDOUT);
	TEST_ASSERT_EQUAL_INT(-ETIMEDOUT, app_run());
	TEST_ASSERT_EQUAL_UINT(3, count_output("IMU_READ_FAIL"));
	TEST_ASSERT_EQUAL_UINT(0, count_output("IMU_SAMPLE_OK"));
	TEST_ASSERT_NOT_NULL(strstr(console_output, "WHO_AM_I: 0x6c\nIMU_INIT_OK\n"));
}

/** @brief Stateful callbacks supply a sample and verify retry-counter recovery. */
void test_run_success_resets_consecutive_failure_counter(void)
{
	uint8_t supplied = 0x6c;

	expect_identity(&supplied, 0);
	__cmock_imu_init_Stub(initialize_callback);
	__cmock_imu_read_Stub(read_sequence_callback);
	expect_sample_format();
	TEST_ASSERT_EQUAL_INT(-ETIMEDOUT, app_run());
	TEST_ASSERT_EQUAL_UINT(1, init_calls);
	TEST_ASSERT_EQUAL_UINT(6, read_calls);
	TEST_ASSERT_EQUAL_UINT(5, count_output("IMU_READ_FAIL"));
	TEST_ASSERT_EQUAL_UINT(1, count_output("IMU_SAMPLE_OK"));
}

/** @brief A returned sample followed by formatting failure terminates immediately. */
void test_run_propagates_format_error_without_retry(void)
{
	uint8_t supplied = 0x6c;
	struct imu_sample sample = example_sample;

	expect_identity(&supplied, 0);
	expect_init(0);
	__cmock_imu_read_ExpectAnyArgsAndReturn(0);
	__cmock_imu_read_ReturnThruPtr_sample(&sample);
	__cmock_imu_format_micro_ExpectAndReturn(1000000, NULL, IMU_FORMAT_MICRO_SIZE,
					       -ENOSPC);
	__cmock_imu_format_micro_IgnoreArg_out();
	TEST_ASSERT_EQUAL_INT(-ENOSPC, app_run());
	TEST_ASSERT_EQUAL_UINT(0, count_output("IMU_SAMPLE_OK"));
	TEST_ASSERT_EQUAL_UINT(0, count_output("IMU_READ_FAIL"));
}

extern int unity_main(void);

int main(void)
{
	return unity_main();
}
