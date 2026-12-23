/** @file
 * @brief CMock examples: test app_run() with its dependencies replaced by mocks.
 *
 * Each test shows one CMock feature. After every test the generated runner checks
 * that all expected calls were made. An unexpected call also fails the test.
 */
#include <errno.h>

#include <unity.h>
#include <zephyr/devicetree.h>

#include "application.h"
#include "mock_i2c_bus.h"
#include "mock_imu.h"

#define LSM6DSO_ADDRESS 0x6a
#define LSM6DSO_ID      0x6c

static uint8_t sensor_id;

/** @brief Act as the sensor: answer a WHO_AM_I register read with sensor_id. */
static int answer_who_am_i(const struct device *dev, struct i2c_msg *msgs, uint8_t num_msgs,
			   uint16_t addr, int num_calls)
{
	TEST_ASSERT_EQUAL_HEX16(LSM6DSO_ADDRESS, addr);
	TEST_ASSERT_EQUAL_UINT8(2, num_msgs);
	TEST_ASSERT_EQUAL_HEX8(0x0f, msgs[0].buf[0]);
	msgs[1].buf[0] = sensor_id;
	return 0;
}

/** @brief Let app_run() pass its startup checks and reach the sampling loop. */
static void expect_successful_startup(void)
{
	i2c_bus_transfer_Stub(answer_who_am_i);
	imu_init_ExpectAnyArgsAndReturn(0);
}

/** @brief Unity calls setUp() before every test. */
void setUp(void)
{
	sensor_id = LSM6DSO_ID;
}

/** @brief ExpectAnyArgsAndReturn: expect one call and choose its return value. */
void test_returns_bus_error(void)
{
	i2c_bus_transfer_ExpectAnyArgsAndReturn(-EIO);

	TEST_ASSERT_EQUAL_INT(-EIO, app_run());
}

/** @brief Stub: run your own function in place of the real one. */
void test_rejects_wrong_sensor(void)
{
	sensor_id = 0x00;
	i2c_bus_transfer_Stub(answer_who_am_i);

	TEST_ASSERT_EQUAL_INT(-ENODEV, app_run());
}

/** @brief ExpectAndReturn and IgnoreArg: check the arguments that matter. */
void test_initializes_the_devicetree_sensor(void)
{
	i2c_bus_transfer_Stub(answer_who_am_i);
	imu_init_ExpectAndReturn(NULL, DEVICE_DT_GET(DT_ALIAS(imu0)), -ENODEV);
	imu_init_IgnoreArg_context();

	TEST_ASSERT_EQUAL_INT(-ENODEV, app_run());
}

/** @brief Repeated expectations: return a different value on each call. */
void test_stops_after_three_failed_reads(void)
{
	expect_successful_startup();
	imu_read_ExpectAnyArgsAndReturn(-EIO);
	imu_read_ExpectAnyArgsAndReturn(-EIO);
	imu_read_ExpectAnyArgsAndReturn(-ETIMEDOUT);

	TEST_ASSERT_EQUAL_INT(-ETIMEDOUT, app_run());
}

/** @brief ReturnThruPtr: fill output parameters. A good sample resets the failure count. */
void test_good_sample_resets_failure_count(void)
{
	struct imu_sample sample = {
		.accel_u_ms2 = {1, 2, 3},
		.gyro_u_radps = {4, 5, 6},
	};
	/* The application formats acceleration and rotation axis by axis. */
	const int32_t format_order[] = {1, 4, 2, 5, 3, 6};
	char text[] = "0.0";

	expect_successful_startup();
	imu_read_ExpectAnyArgsAndReturn(-EIO);
	imu_read_ExpectAnyArgsAndReturn(-EIO);
	imu_read_ExpectAnyArgsAndReturn(0);
	imu_read_ReturnThruPtr_sample(&sample);
	for (size_t i = 0; i < ARRAY_SIZE(format_order); ++i) {
		imu_format_micro_ExpectAndReturn(format_order[i], NULL, IMU_FORMAT_MICRO_SIZE, 0);
		imu_format_micro_IgnoreArg_out();
		imu_format_micro_ReturnArrayThruPtr_out(text, sizeof(text));
	}
	imu_read_ExpectAnyArgsAndReturn(-EIO);
	imu_read_ExpectAnyArgsAndReturn(-EIO);
	imu_read_ExpectAnyArgsAndReturn(-EIO);

	TEST_ASSERT_EQUAL_INT(-EIO, app_run());
}
