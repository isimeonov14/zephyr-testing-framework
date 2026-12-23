/** @file
 * @brief Print the IMU samples received from a sensor node and report lost ones.
 */
#include <stdbool.h>

#include <ble_stream.h>
#include <imu_packet.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>

LOG_MODULE_REGISTER(receiver, LOG_LEVEL_INF);

static void print_packet(const uint8_t *data, size_t len)
{
	static bool synchronized;
	static uint32_t expected;
	struct imu_packet packet;
	const int32_t *accel = packet.sample.accel_u_ms2;
	const int32_t *gyro = packet.sample.gyro_u_radps;

	if (imu_packet_decode(&packet, data, len) != 0) {
		LOG_WRN("Ignored packet with unexpected length %u", (unsigned int)len);
		return;
	}

	/* A lower number means that the sensor node restarted. */
	if (synchronized && packet.sequence > expected) {
		printk("IMU_LOST count=%u\n", packet.sequence - expected);
	}
	synchronized = true;
	expected = packet.sequence + 1;

	/* Units: micro-metres per second squared and micro-radians per second. */
	printk("IMU_RECEIVED seq=%u accel=%d,%d,%d gyro=%d,%d,%d\n", packet.sequence,
	       accel[0], accel[1], accel[2], gyro[0], gyro[1], gyro[2]);
}

int main(void)
{
	int rc;

	printk("RECEIVER_START board=%s\n", CONFIG_BOARD);
	rc = ble_stream_receiver_start(print_packet);
	if (rc != 0) {
		LOG_ERR("BLE unavailable (%d)", rc);
	}
	return rc;
}
