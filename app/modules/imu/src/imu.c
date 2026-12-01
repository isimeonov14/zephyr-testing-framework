/** @file
 * @brief Zephyr sensor acquisition and fixed-point formatting.
 */
#include <imu.h>

#include <errno.h>
#include <limits.h>
#include <string.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(portable_imu, CONFIG_PORTABLE_IMU_LOG_LEVEL);

static int read_channel(const struct device *device, enum sensor_channel channel,
			int32_t result[3])
{
	struct sensor_value values[3];
	int rc = sensor_channel_get(device, channel, values);

	if (rc != 0) {
		LOG_DBG("%s: channel %d read failed (%d)", device->name, (int)channel, rc);
		return rc;
	}
	for (size_t i = 0; i < 3; ++i) {
		int64_t micro = sensor_value_to_micro(&values[i]);

		if (micro < INT32_MIN || micro > INT32_MAX) {
			LOG_ERR("%s: channel %d axis %u exceeds int32 micro-unit range",
				device->name, (int)channel, (unsigned int)i);
			return -ERANGE;
		}
		result[i] = (int32_t)micro;
	}
	return 0;
}

int imu_init(struct imu_context *context, const struct device *device)
{
	if (context == NULL || device == NULL) {
		LOG_ERR("Invalid context or device pointer");
		return -EINVAL;
	}

	// Check if the function is called from an ISR context
	if (k_is_in_isr()) {
		LOG_ERR("Function called from ISR context");
		return -EWOULDBLOCK;
	}

	if (context->initialized) {
		return -EALREADY;
	}

	if (!device_is_ready(device)) {
		LOG_ERR("Sensor %s is not ready", device->name);
		return -ENODEV;
	}

	int rc = k_mutex_init(&context->lock);

	if (rc != 0) {
		LOG_ERR("%s: mutex initialization failed (%d)", device->name, rc);
		return rc;
	}

	context->device = device;
	context->initialized = true;
	LOG_INF("Initialized sensor %s", device->name);
	return 0;
}

int imu_read(struct imu_context *context, struct imu_sample *sample)
{
	struct imu_sample next;
	int rc;
	int unlock_rc;

	if (context == NULL || sample == NULL) {
		return -EINVAL;
	}

	if (k_is_in_isr()) {
		return -EWOULDBLOCK;
	}

	if (!context->initialized) {
		return -EACCES;
	}

	rc = k_mutex_lock(&context->lock, K_FOREVER);
	if (rc != 0) {
		LOG_ERR("%s: mutex lock failed (%d)", context->device->name, rc);
		return rc;
	}

	rc = sensor_sample_fetch(context->device);
	if (rc != 0) {
		LOG_DBG("%s: sample fetch failed (%d)", context->device->name, rc);
	}

	if (rc == 0) {
		rc = read_channel(context->device, SENSOR_CHAN_ACCEL_XYZ, next.accel_u_ms2);
	}

	if (rc == 0) {
		rc = read_channel(context->device, SENSOR_CHAN_GYRO_XYZ, next.gyro_u_radps);
	}

	unlock_rc = k_mutex_unlock(&context->lock);
	if (rc != 0) {
		return rc;
	}

	if (unlock_rc != 0) {
		LOG_ERR("%s: mutex unlock failed (%d)", context->device->name, unlock_rc);
		return unlock_rc;
	}

	*sample = next;

	return 0;
}

int imu_format_micro(int32_t value, char *out, size_t len)
{
	char buffer[IMU_FORMAT_MICRO_SIZE];
	char *cursor = buffer + sizeof(buffer);
	uint32_t magnitude = value < 0 ? (uint32_t)(-(int64_t)value) : (uint32_t)value;
	size_t size;

	// Check for invalid output buffer or zero length
	if (out == NULL || len == 0) {
		return -EINVAL;
	}

	*--cursor = '\0';
	for (size_t i = 0; i < 6; ++i) {
		*--cursor = (char)('0' + magnitude % 10);
		magnitude /= 10;
	}

	*--cursor = '.';
	do {
		*--cursor = (char)('0' + magnitude % 10);
		magnitude /= 10;
	} while (magnitude != 0);
	if (value < 0) {
		*--cursor = '-';
	}

	size = (size_t)(buffer + sizeof(buffer) - cursor);
	if (size > len) {
		return -ENOSPC;
	}

	// Copy the string to the buffer
	memcpy(out, cursor, size);
	return 0;
}
