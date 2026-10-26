/** @file
 * @brief Contract tests using real Zephyr device dispatch and synchronization.
 */
#include <errno.h>
#include <limits.h>
#include <string.h>
#include <imu/imu.h>
#include <imu/format.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/ztest.h>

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

DEVICE_DEFINE(imu_fake_first, "imu_fake_first", NULL, NULL, &first, NULL,
	      POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &fake_api);
DEVICE_DEFINE(imu_fake_second, "imu_fake_second", NULL, NULL, &second, NULL,
	      POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &fake_api);
DEVICE_DEFINE(imu_fake_unready, "imu_fake_unready", fail_init, NULL, NULL, NULL,
	      POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &fake_api);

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

static void *setup(void)
{
	zassert_ok(imu_init(&context, DEVICE_GET(imu_fake_first)));
	return NULL;
}

ZTEST(imu, test_initialization_contract)
{
	struct imu_context uninitialized = {0};
	struct imu_sample sample = {0};

	zassert_equal(imu_init(NULL, DEVICE_GET(imu_fake_first)), -EINVAL);
	zassert_equal(imu_init(&uninitialized, NULL), -EINVAL);
	zassert_equal(imu_read(&uninitialized, &sample), -EACCES);
	zassert_equal(imu_init(&uninitialized, DEVICE_GET(imu_fake_unready)), -ENODEV);
	zassert_ok(imu_init(&uninitialized, DEVICE_GET(imu_fake_first)));
	zassert_equal(imu_init(&uninitialized, DEVICE_GET(imu_fake_second)), -EALREADY);
	zassert_ok(imu_read(&uninitialized, &sample));
	zassert_equal(sample.accel_u_ms2[0], 1250000);
	zassert_equal(imu_read(NULL, &sample), -EINVAL);
	zassert_equal(imu_read(&context, NULL), -EINVAL);
}

ZTEST(imu, test_complete_sample_and_units)
{
	struct imu_sample sample;
	const int32_t accel[] = {1250000, -1, -2500000};
	const int32_t gyro[] = {125, -1000001, 3000000};

	zassert_ok(imu_read(&context, &sample));
	zassert_mem_equal(sample.accel_u_ms2, accel, sizeof(accel));
	zassert_mem_equal(sample.gyro_u_radps, gyro, sizeof(gyro));
	zassert_equal(first.fetch_count, 1);
	zassert_equal(first.get_count, 2);
}

static void expect_unchanged(int error)
{
	struct imu_sample sample;
	struct imu_sample original;

	memset(&sample, 0x5a, sizeof(sample));
	original = sample;
	zassert_equal(imu_read(&context, &sample), error);
	zassert_mem_equal(&sample, &original, sizeof(sample));
}

ZTEST(imu, test_fetch_failure_and_recovery)
{
	struct imu_sample sample;

	first.fetch_error = -EIO;
	expect_unchanged(-EIO);
	zassert_equal(first.get_count, 0);
	first.fetch_error = 0;
	zassert_ok(imu_read(&context, &sample));
}

ZTEST(imu, test_accel_failure_is_transactional)
{
	first.accel_error = -ENOTSUP;
	expect_unchanged(-ENOTSUP);
	zassert_equal(first.get_count, 1);
}

ZTEST(imu, test_gyro_failure_is_transactional)
{
	first.gyro_error = -EIO;
	expect_unchanged(-EIO);
	zassert_equal(first.get_count, 2);
}

ZTEST(imu, test_conversion_boundaries)
{
	struct imu_sample sample;

	first.accel[0] = (struct sensor_value){2147, 483647};
	first.gyro[2] = (struct sensor_value){-2147, -483648};
	zassert_ok(imu_read(&context, &sample));
	zassert_equal(sample.accel_u_ms2[0], INT32_MAX);
	zassert_equal(sample.gyro_u_radps[2], INT32_MIN);
}

ZTEST(imu, test_overflow_on_every_axis)
{
	for (size_t channel = 0; channel < 2; ++channel) {
		struct sensor_value *values = channel == 0 ? first.accel : first.gyro;

		for (size_t axis = 0; axis < 3; ++axis) {
			struct sensor_value saved = values[axis];

			values[axis] = (struct sensor_value){2147, 483648};
			expect_unchanged(-ERANGE);
			values[axis] = (struct sensor_value){-2147, -483649};
			expect_unchanged(-ERANGE);
			values[axis] = saved;
		}
	}
}

ZTEST(imu, test_independent_instances)
{
	struct imu_context other = {0};
	struct imu_sample sample;

	second.accel[0].val1 = 42;
	zassert_ok(imu_init(&other, DEVICE_GET(imu_fake_second)));
	zassert_ok(imu_read(&other, &sample));
	zassert_equal(sample.accel_u_ms2[0], 42000000);
	zassert_equal(first.fetch_count, 0);
	zassert_ok(imu_read(&context, &sample));
	zassert_equal(sample.accel_u_ms2[0], 1250000);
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

ZTEST(imu, test_concurrent_readers_are_serialized)
{
	struct imu_sample sample;

	first.yield_in_driver = true;
	k_thread_create(&reader_thread, reader_stack, K_THREAD_STACK_SIZEOF(reader_stack),
			concurrent_reader, NULL, NULL, NULL, K_PRIO_PREEMPT(1), 0, K_NO_WAIT);
	zassert_ok(k_sem_take(&reader_started, K_SECONDS(1)));
	for (size_t i = 0; i < 10; ++i) {
		zassert_ok(imu_read(&context, &sample));
	}
	zassert_ok(k_thread_join(&reader_thread, K_SECONDS(2)));
	zassert_ok(reader_result);
	zassert_false(first.overlap, "Driver transactions overlapped");
	zassert_equal(first.fetch_count, 20);
}

#ifdef CONFIG_PORTABLE_IMU_FORMAT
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
#endif

ZTEST_SUITE(imu, NULL, setup, before, NULL, NULL);
