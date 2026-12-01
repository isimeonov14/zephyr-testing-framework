/** @file
 * @brief Contract tests using real Zephyr device dispatch and synchronization.
 *
 * The IMU module and Zephyr mutexes are real; three registered fake sensor
 * devices replace physical hardware. See ../README.md for a walkthrough of
 * each test, the Twister configuration, and execution instructions.
 */
#include <errno.h>
#include <limits.h>
#include <string.h>
#include <imu.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/ztest.h>

/* (Helpers) Fake sensor state, driver callbacks, and device registration. */

/** @brief Controllable sensor readings, injected errors, and call observations. */
struct fake_sensor {
	struct sensor_value accel[3];
	struct sensor_value gyro[3];
	int fetch_error;
	int accel_error;
	int gyro_error;
	unsigned int fetch_count;
	unsigned int get_count;
	bool yield_in_driver;
	bool transaction_active;
	bool overlap;
};

static struct fake_sensor first;
static struct fake_sensor second;
static struct imu_context context;

/* A sleep gives another reader a chance to run while a transaction is active. */
static int fake_fetch(const struct device *device, enum sensor_channel channel)
{
	struct fake_sensor *fake = device->data;

	zassert_equal(channel, SENSOR_CHAN_ALL);
	++fake->fetch_count;
	if (fake->fetch_error != 0) {
		return fake->fetch_error;
	}
	if (fake->yield_in_driver) {
		if (fake->transaction_active) {
			fake->overlap = true;
		}
		fake->transaction_active = true;
		k_msleep(1);
	}
	return 0;
}

/* End the simulated fetch -> accel -> gyro transaction at the gyro read.
 * Copy values even on injected errors to exercise the module's temporary sample.
 */
static int fake_get(const struct device *device, enum sensor_channel channel,
		    struct sensor_value *values)
{
	struct fake_sensor *fake = device->data;

	++fake->get_count;
	if (channel == SENSOR_CHAN_ACCEL_XYZ) {
		memcpy(values, fake->accel, sizeof(fake->accel));
		return fake->accel_error;
	}
	if (channel == SENSOR_CHAN_GYRO_XYZ) {
		memcpy(values, fake->gyro, sizeof(fake->gyro));
		fake->transaction_active = false;
		return fake->gyro_error;
	}
	return -ENOTSUP;
}

static DEVICE_API(sensor, fake_api) = {
	.sample_fetch = fake_fetch,
	.channel_get = fake_get,
};

static int fail_init(const struct device *device)
{
	ARG_UNUSED(device);
	return -EIO;
}

/* Fake sensor devices */

DEVICE_DEFINE(imu_fake_first, "imu_fake_first", NULL, NULL, &first, NULL,
	      POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &fake_api);
DEVICE_DEFINE(imu_fake_second, "imu_fake_second", NULL, NULL, &second, NULL,
	      POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &fake_api);
DEVICE_DEFINE(imu_fake_unready, "imu_fake_unready", fail_init, NULL, NULL, NULL,
	      POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &fake_api);

/* Suite fixtures and test helpers. */

/** @brief Reset fake readings, failures, counters, and overlap flags before each test.
 *
 * The suite's initialized context is retained; only fake device data is reset.
 */
static void before(void *fixture)
{
	ARG_UNUSED(fixture);
	memset(&first, 0, sizeof(first));
	memset(&second, 0, sizeof(second));
	first.accel[0] = (struct sensor_value){1, 250000};
	first.accel[1] = (struct sensor_value){0, -1};
	first.accel[2] = (struct sensor_value){-2, -500000};
	first.gyro[0] = (struct sensor_value){0, 125};
	first.gyro[1] = (struct sensor_value){-1, -1};
	first.gyro[2] = (struct sensor_value){3, 0};
}

/** @brief Bind the shared, initially zeroed context to the first sensor once. */
static void *setup(void)
{
	zassert_ok(imu_init(&context, DEVICE_GET(imu_fake_first)));
	return NULL;
}

/** @brief Verify a failed read returns the expected error without changing any output byte.
 *
 * Fill the destination with a recognizable 0x5a pattern before calling imu_read().
 */
static void expect_unchanged(int error)
{
	struct imu_sample sample;
	struct imu_sample original;

	memset(&sample, 0x5a, sizeof(sample));
	original = sample;
	zassert_equal(imu_read(&context, &sample), error);
	zassert_mem_equal(&sample, &original, sizeof(sample));
}

static K_THREAD_STACK_DEFINE(reader_stack, 2048);
static struct k_thread reader_thread;
static K_SEM_DEFINE(reader_started, 0, 1);
static int reader_result;

static void concurrent_reader(void *p1, void *p2, void *p3)
{
	struct imu_sample sample;

	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);
	k_sem_give(&reader_started);
	reader_result = 0;
	for (size_t i = 0; i < 10; ++i) {
		int rc = imu_read(&context, &sample);

		if (rc != 0) {
			reader_result = rc;
			return;
		}
	}
}

/* START: Acquisition tests. */

/** @brief Reject invalid use and preserve the original binding after reinitialization.
 *
 * Check NULL arguments, reads before initialization, and an unready device.
 * Retry initialization with a ready device, then attempt to bind a second one.
 * Expect the documented errors and a successful read from the first device.
 */
ZTEST(imu, test_initialization_contract)
{
	struct imu_context uninitialized = {0};
	struct imu_sample sample = {0};

	// NULL context or device
	zassert_equal(imu_init(NULL, DEVICE_GET(imu_fake_first)), -EINVAL);
	zassert_equal(imu_init(&uninitialized, NULL), -EINVAL);

	// Reading before initializaiton
	zassert_equal(imu_read(&uninitialized, &sample), -EACCES);

	// Initializing with a non-ready device and retrying with a ready device
	zassert_equal(imu_init(&uninitialized, DEVICE_GET(imu_fake_unready)), -ENODEV);
	zassert_ok(imu_init(&uninitialized, DEVICE_GET(imu_fake_first)));

	// Attempting to reinitialize with a second device
	zassert_equal(imu_init(&uninitialized, DEVICE_GET(imu_fake_second)), -EALREADY);
	zassert_ok(imu_read(&uninitialized, &sample));
	zassert_equal(sample.accel_u_ms2[0], 1250000);

	// NULL sample pointer or context during read
	zassert_equal(imu_read(NULL, &sample), -EINVAL);
	zassert_equal(imu_read(&context, NULL), -EINVAL);
}

/** @brief Convert all six signed readings into the public micro-unit representation.
 *
 * Read the fixture's positive, negative, and fractional values. Compare both
 * XYZ arrays exactly and require one fetch followed by two channel-get calls.
 */
ZTEST(imu, test_complete_sample_and_units)
{
	struct imu_sample sample;
	const int32_t accel[] = {1250000, -1, -2500000};
	const int32_t gyro[] = {125, -1000001, 3000000};

	zassert_ok(imu_read(&context, &sample)); // fill sample with the fixture's known values
	zassert_mem_equal(sample.accel_u_ms2, accel, sizeof(accel));
	zassert_mem_equal(sample.gyro_u_radps, gyro, sizeof(gyro));
	zassert_equal(first.fetch_count, 1); // one fetch for the whole sample
	zassert_equal(first.get_count, 2); // one for accel, one for gyro
}

/** @brief Stop after a failed fetch and allow the next read to recover.
 *
 * Inject -EIO at sample_fetch: output must stay unchanged and channel_get must
 * not be called. Clear the injected error and require a successful read using
 * the same context, without reinitialization.
 */
ZTEST(imu, test_fetch_failure_and_recovery)
{
	struct imu_sample sample;

	first.fetch_error = -EIO;
	expect_unchanged(-EIO);
	zassert_equal(first.get_count, 0); //Expect no channel_get calls after a failed fetch

	// Clear the injected error and verify a successful read afterward
	first.fetch_error = 0;
	zassert_ok(imu_read(&context, &sample));
}

/** @brief Keep the whole output unchanged when the accelerometer read fails.
 *
 * Inject -ENOTSUP at the first channel read. Expect that exact error, unchanged
 * output, and only one channel-get call: the gyroscope read must be skipped.
 */
ZTEST(imu, test_accel_failure_is_transactional)
{
	first.accel_error = -ENOTSUP;
	expect_unchanged(-ENOTSUP); // expect the accel read to fail and return -ENOTSUP
	zassert_equal(first.get_count, 1); // Gyro read should not happen
}

/** @brief Do not publish partial accelerometer data when the gyroscope read fails.
 *
 * Let the accelerometer read succeed, then inject -EIO at the gyroscope read.
 * Both channel-get calls occur, but the caller's entire sample stays unchanged.
 */
ZTEST(imu, test_gyro_failure_is_transactional)
{
	first.gyro_error = -EIO;
	expect_unchanged(-EIO); //expect the gyro read to fail and return -EIO
	zassert_equal(first.get_count, 2); // Both reads should have been attempeted
}

/** @brief Accept exactly the largest and smallest representable int32 micro-values.
 *
 * Acceleration X converts to INT32_MAX; gyroscope Z converts to INT32_MIN.
 * Neither boundary should be rejected as overflow or lose precision.
 */
ZTEST(imu, test_conversion_boundaries)
{
	struct imu_sample sample;

	first.accel[0] = (struct sensor_value){2147, 483647};
	first.gyro[2] = (struct sensor_value){-2147, -483648};
	zassert_ok(imu_read(&context, &sample));
	zassert_equal(sample.accel_u_ms2[0], INT32_MAX);
	zassert_equal(sample.gyro_u_radps[2], INT32_MIN);
}

/** @brief Reject values one micro-unit outside either int32 limit on all six axes.
 *
 * Exercise two channels times three axes times two limits (12 failing reads).
 * Each must return -ERANGE and preserve every byte of the destination sample.
 * Restore each axis before moving on so failures remain isolated.
 */
ZTEST(imu, test_overflow_on_every_axis)
{
	for (size_t channel = 0; channel < 2; ++channel) {
		struct sensor_value *values = channel == 0 ? first.accel : first.gyro;

		for (size_t axis = 0; axis < 3; ++axis) {
			struct sensor_value saved = values[axis];

			// Upper overflow
			values[axis] = (struct sensor_value){2147, 483648};
			expect_unchanged(-ERANGE);

			// Lower overflow
			values[axis] = (struct sensor_value){-2147, -483649};
			expect_unchanged(-ERANGE);
			values[axis] = saved;
		}
	}
}

/** @brief Keep two contexts bound to their own sensor devices.
 *
 * Give the second sensor a distinct acceleration X value of 42 units. Reading
 * its context must return 42000000 micro-units without fetching the first sensor.
 * The original context must still return the first sensor's value afterward.
 */
ZTEST(imu, test_independent_instances)
{
	struct imu_context other = {0};
	struct imu_sample sample;

	// Give the second sensor a distinct acceleration X value of 42 units.
	second.accel[0].val1 = 42;
	zassert_ok(imu_init(&other, DEVICE_GET(imu_fake_second)));
	zassert_ok(imu_read(&other, &sample));
	zassert_equal(sample.accel_u_ms2[0], 42000000); // 42 units in micro-units

	// Verify the original context still returns the first sensor's value afterward.
	zassert_equal(first.fetch_count, 0);
	zassert_ok(imu_read(&context, &sample));
	zassert_equal(sample.accel_u_ms2[0], 1250000); // 1.25 units in micro-units
}

/** @brief Serialize complete driver transactions when two threads share one context.
 *
 * Each thread performs ten reads. The fake fetch sleeps with its transaction
 * marked active, exposing an opportunity for overlap if locking is missing.
 * Require both readers to finish successfully, 20 fetches, and no overlap flag.
 * This exercises one scheduling pattern, not every possible thread interleaving.
 */
ZTEST(imu, test_concurrent_readers_are_serialized)
{
	struct imu_sample sample;

	first.yield_in_driver = true; // Mark the first fake sensor to yield while its transaction is active.

	// Start a second thread that will attempt to read from the same context.
	k_thread_create(&reader_thread, reader_stack, K_THREAD_STACK_SIZEOF(reader_stack),
			concurrent_reader, NULL, NULL, NULL, K_PRIO_PREEMPT(1), 0, K_NO_WAIT);

	// Wait for the second thread to start and attempt its first read.
	zassert_ok(k_sem_take(&reader_started, K_SECONDS(1)));

	for (size_t i = 0; i < 10; ++i) {
		zassert_ok(imu_read(&context, &sample));
	}

	// Wait for the second thread to finish and check its result.
	zassert_ok(k_thread_join(&reader_thread, K_SECONDS(2)));
	zassert_ok(reader_result);

	zassert_false(first.overlap, "Driver transactions overlapped"); // No overlap should have occurred
	zassert_equal(first.fetch_count, 20); // 20 total fetches should have occurred
}

/* Formatting tests. */

/** @brief Produce exact six-decimal strings for signs, small values, and int32 limits.
 *
 * Compare eight table entries, including zero, +/- one micro-unit, whole units,
 * 0.999999, and both integer limits.
 */
ZTEST(imu, test_format_boundaries)
{
	static const struct {
		int32_t value;
		const char *expected;
	} cases[] = {
		{0, "0.000000"}, {1, "0.000001"}, {-1, "-0.000001"},
		{1000000, "1.000000"}, {-1000000, "-1.000000"},
		{999999, "0.999999"}, {INT32_MIN, "-2147.483648"},
		{INT32_MAX, "2147.483647"},
	};

	for (size_t i = 0; i < ARRAY_SIZE(cases); ++i) {
		char buffer[IMU_FORMAT_MICRO_SIZE];

		zassert_ok(imu_format_micro(cases[i].value, buffer, sizeof(buffer)));
		zassert_str_equal(buffer, cases[i].expected);
	}
}

/** @brief Reject invalid or short buffers and respect an exact-fit buffer boundary.
 *
 * Check NULL and zero-capacity arguments. For the longest signed output, every
 * positive capacity below the required size must return -ENOSPC without writes.
 * An exact fit must include the NUL terminator and leave the next byte untouched.
 */
ZTEST(imu, test_format_capacity_and_arguments)
{
	char buffer[IMU_FORMAT_MICRO_SIZE + 1];
	char original[IMU_FORMAT_MICRO_SIZE + 1];
	const char *expected = "-2147.483648";
	size_t required = strlen(expected) + 1;

	memset(buffer, 0x5a, sizeof(buffer));
	memcpy(original, buffer, sizeof(buffer));
	zassert_equal(imu_format_micro(0, NULL, 10), -EINVAL);
	zassert_equal(imu_format_micro(0, buffer, 0), -EINVAL);
	for (size_t size = 1; size < required; ++size) {
		zassert_equal(imu_format_micro(INT32_MIN, buffer, size), -ENOSPC);
		zassert_mem_equal(buffer, original, sizeof(buffer));
	}
	zassert_ok(imu_format_micro(INT32_MIN, buffer, required));
	zassert_str_equal(buffer, expected);
	zassert_equal(buffer[required], 0x5a);
}
/* One-time context initialization; fresh fake sensor data before every test. */
ZTEST_SUITE(imu, NULL, setup, before, NULL, NULL);
