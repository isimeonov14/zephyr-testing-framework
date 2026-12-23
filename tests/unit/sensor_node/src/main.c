/** @file
 * @brief CMock examples: test app_run() with the IMU and BLE modules replaced by mocks.
 *
 * Each test shows one CMock feature. After every test the generated runner checks
 * that all expected calls were made. An unexpected call also fails the test.
 */
#include <errno.h>

#include <imu_packet.h>
#include <unity.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>

#include "application.h"
#include "mock_ble_stream.h"
#include "mock_imu.h"

static struct imu_sample sample = {
	.accel_u_ms2 = {1, 2, 3},
	.gyro_u_radps = {4, 5, 6},
};
static unsigned int packets_sent;

/** @brief Unity calls setUp() before every test. */
void setUp(void)
{
	packets_sent = 0;
}

/** @brief Let app_run() start and reach the sampling loop. */
static void expect_successful_startup(void)
{
	imu_init_ExpectAnyArgsAndReturn(0);
	ble_stream_sender_start_ExpectAndReturn(0);
}

/** @brief Three failed reads in a row end app_run(), and with it the test. */
static void expect_sampling_to_stop(void)
{
	imu_read_ExpectAnyArgsAndReturn(-EIO);
	imu_read_ExpectAnyArgsAndReturn(-EIO);
	imu_read_ExpectAnyArgsAndReturn(-ETIMEDOUT);
}

/** @brief Deliver one sample. */
static void expect_good_read(void)
{
	imu_read_ExpectAnyArgsAndReturn(0);
	imu_read_ReturnThruPtr_sample(&sample);
}

/** @brief Check the packet contents, then report that no receiver is connected. */
static int check_packet_while_disconnected(const void *data, size_t len, int num_calls)
{
	struct imu_packet packet;

	TEST_ASSERT_EQUAL_INT(0, imu_packet_decode(&packet, data, len));
	TEST_ASSERT_EQUAL_UINT32(num_calls, packet.sequence);
	TEST_ASSERT_EQUAL_INT32_ARRAY(sample.accel_u_ms2, packet.sample.accel_u_ms2, 3);
	TEST_ASSERT_EQUAL_INT32_ARRAY(sample.gyro_u_radps, packet.sample.gyro_u_radps, 3);
	++packets_sent;
	return -ENOTCONN;
}

/** @brief ExpectAndReturn and IgnoreArg: check the arguments that matter. */
void test_returns_error_when_sensor_is_missing(void)
{
	imu_init_ExpectAndReturn(NULL, DEVICE_DT_GET(DT_ALIAS(imu0)), -ENODEV);
	imu_init_IgnoreArg_context();

	TEST_ASSERT_EQUAL_INT(-ENODEV, app_run());
}

/** @brief Repeated expectations: return a different value on each call. */
void test_stops_after_three_failed_reads(void)
{
	expect_successful_startup();
	expect_sampling_to_stop();

	TEST_ASSERT_EQUAL_INT(-ETIMEDOUT, app_run());
}

/** @brief IgnoreAndReturn: the dependency matters, but its calls do not. */
void test_keeps_reading_when_ble_cannot_start(void)
{
	imu_init_ExpectAnyArgsAndReturn(0);
	ble_stream_sender_start_ExpectAndReturn(-EIO);
	imu_format_micro_IgnoreAndReturn(0);
	ble_stream_send_IgnoreAndReturn(-ENOTCONN);
	expect_good_read();
	expect_good_read();
	expect_sampling_to_stop();

	TEST_ASSERT_EQUAL_INT(-ETIMEDOUT, app_run());
}

/** @brief Stub: run your own function in place of the real one. */
void test_numbers_every_sample_and_continues_when_not_sent(void)
{
	expect_successful_startup();
	imu_format_micro_IgnoreAndReturn(0);
	ble_stream_send_Stub(check_packet_while_disconnected);
	expect_good_read();
	expect_good_read();
	expect_good_read();
	expect_sampling_to_stop();

	TEST_ASSERT_EQUAL_INT(-ETIMEDOUT, app_run());
	TEST_ASSERT_EQUAL_UINT(3, packets_sent);
}

/** @brief ReturnThruPtr: fill output parameters. A good sample resets the failure count. */
void test_good_sample_resets_failure_count(void)
{
	/* The application formats acceleration and rotation axis by axis. */
	const int32_t format_order[] = {1, 4, 2, 5, 3, 6};
	char text[] = "0.0";

	expect_successful_startup();
	imu_read_ExpectAnyArgsAndReturn(-EIO);
	imu_read_ExpectAnyArgsAndReturn(-EIO);
	expect_good_read();
	for (size_t i = 0; i < ARRAY_SIZE(format_order); ++i) {
		imu_format_micro_ExpectAndReturn(format_order[i], NULL, IMU_FORMAT_MICRO_SIZE, 0);
		imu_format_micro_IgnoreArg_out();
		imu_format_micro_ReturnArrayThruPtr_out(text, sizeof(text));
	}
	ble_stream_send_ExpectAnyArgsAndReturn(0);
	expect_sampling_to_stop();

	TEST_ASSERT_EQUAL_INT(-ETIMEDOUT, app_run());
}
