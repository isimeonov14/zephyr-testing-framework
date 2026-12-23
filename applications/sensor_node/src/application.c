/** @file
 * @brief Read the IMU at a fixed interval, print each sample and stream it over BLE.
 */
#include "application.h"

#include <ble_stream.h>
#include <imu.h>
#include <imu_packet.h>
#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>

LOG_MODULE_REGISTER(imu_app, CONFIG_IMU_APP_LOG_LEVEL);

#define IMU_NODE DT_ALIAS(imu0)
#if !DT_NODE_HAS_STATUS(IMU_NODE, okay)
#error "Provide an enabled imu0 devicetree alias"
#endif

static const struct device *const imu_device = DEVICE_DT_GET(IMU_NODE);

/** @brief Print both XYZ triplets, followed by a success marker.
 * @param sample Sample to print.
 * @return 0 on success, or a negative errno from formatting.
 */
static int print_sample(const struct imu_sample *sample)
{
	char accel[3][IMU_FORMAT_MICRO_SIZE];
	char gyro[3][IMU_FORMAT_MICRO_SIZE];
	int rc;

	for (size_t i = 0; i < 3; ++i) {
		rc = imu_format_micro(sample->accel_u_ms2[i], accel[i], sizeof(accel[i]));
		if (rc != 0) {
			return rc;
		}
		rc = imu_format_micro(sample->gyro_u_radps[i], gyro[i], sizeof(gyro[i]));
		if (rc != 0) {
			return rc;
		}
	}

	printk("accel: %s %s %s\n", accel[0], accel[1], accel[2]);
	printk("gyro : %s %s %s\n", gyro[0], gyro[1], gyro[2]);
	printk("IMU_SAMPLE_OK\n");

	return 0;
}

/** @brief Send a sample without waiting. It is dropped if it cannot be sent. */
static void stream_sample(const struct imu_packet *packet)
{
	uint8_t data[IMU_PACKET_SIZE];
	int rc;

	imu_packet_encode(packet, data);
	rc = ble_stream_send(data, sizeof(data));
	if (rc != 0) {
		LOG_DBG("Sample %u not sent (%d)", packet->sequence, rc);
	}
}

int app_run(void)
{
	struct imu_context context = {0};
	struct imu_packet packet = {0};
	unsigned int failures = 0;
	int64_t next_read;
	int rc;

	/* The system test waits for the console lines printed in this file. */
	printk("SENSOR_NODE_START board=%s\n", CONFIG_BOARD);

	rc = imu_init(&context, imu_device);
	if (rc != 0) {
		printk("IMU_INIT_FAIL rc=%d\n", rc);
		return rc;
	}
	printk("IMU_INIT_OK\n");

	rc = ble_stream_sender_start();
	if (rc != 0) {
		LOG_ERR("BLE unavailable (%d), continuing without it", rc);
	}

	next_read = k_uptime_get();
	while (true) {
		next_read += CONFIG_IMU_APP_SAMPLE_PERIOD_MS;
		k_sleep(K_TIMEOUT_ABS_MS(next_read));

		rc = imu_read(&context, &packet.sample);
		if (rc != 0) {
			++failures;
			printk("IMU_READ_FAIL rc=%d\n", rc);
			LOG_WRN("Sample failed (%d), consecutive failures: %u", rc, failures);
			if (failures >= CONFIG_IMU_APP_MAX_FAILURES) {
				LOG_ERR("Sampling stopped after repeated acquisition failures");
				return rc;
			}
			continue;
		}
		failures = 0;

		rc = print_sample(&packet.sample);
		if (rc != 0) {
			LOG_ERR("Sample formatting failed (%d)", rc);
			return rc;
		}

		stream_sample(&packet);
		++packet.sequence;
	}
}
