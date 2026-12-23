/** @file
 * @brief Fake IMU: sample n reads acceleration n, n+1, n+2 and rotation -n, -n-1, -n-2.
 */
#define DT_DRV_COMPAT vnd_fake_imu

#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>

struct fake_imu_data {
	int32_t count;
};

static int fake_imu_fetch(const struct device *dev, enum sensor_channel channel)
{
	struct fake_imu_data *data = dev->data;

	if (channel != SENSOR_CHAN_ALL) {
		return -ENOTSUP;
	}
	++data->count;
	return 0;
}

static int fake_imu_get(const struct device *dev, enum sensor_channel channel,
			struct sensor_value *values)
{
	const struct fake_imu_data *data = dev->data;

	if (channel != SENSOR_CHAN_ACCEL_XYZ && channel != SENSOR_CHAN_GYRO_XYZ) {
		return -ENOTSUP;
	}
	for (int axis = 0; axis < 3; ++axis) {
		int32_t value = data->count + axis;

		values[axis].val1 = channel == SENSOR_CHAN_ACCEL_XYZ ? value : -value;
		values[axis].val2 = 0;
	}
	return 0;
}

static DEVICE_API(sensor, fake_imu_api) = {
	.sample_fetch = fake_imu_fetch,
	.channel_get = fake_imu_get,
};

#define FAKE_IMU_DEFINE(inst)                                                                      \
	static struct fake_imu_data data_##inst;                                                   \
	SENSOR_DEVICE_DT_INST_DEFINE(inst, NULL, NULL, &data_##inst, NULL, POST_KERNEL,            \
				     CONFIG_SENSOR_INIT_PRIORITY, &fake_imu_api);

DT_INST_FOREACH_STATUS_OKAY(FAKE_IMU_DEFINE)
