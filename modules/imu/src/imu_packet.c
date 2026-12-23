/** @file
 * @brief Conversion between IMU packets and bytes.
 */
#include <imu_packet.h>

#include <errno.h>
#include <zephyr/sys/byteorder.h>

void imu_packet_encode(const struct imu_packet *packet, uint8_t out[IMU_PACKET_SIZE])
{
	sys_put_le32(packet->sequence, &out[0]);
	for (size_t i = 0; i < 3; ++i) {
		sys_put_le32((uint32_t)packet->sample.accel_u_ms2[i], &out[4 + 4 * i]);
		sys_put_le32((uint32_t)packet->sample.gyro_u_radps[i], &out[16 + 4 * i]);
	}
}

int imu_packet_decode(struct imu_packet *packet, const uint8_t *data, size_t len)
{
	if (packet == NULL || data == NULL || len != IMU_PACKET_SIZE) {
		return -EINVAL;
	}

	packet->sequence = sys_get_le32(&data[0]);
	for (size_t i = 0; i < 3; ++i) {
		packet->sample.accel_u_ms2[i] = (int32_t)sys_get_le32(&data[4 + 4 * i]);
		packet->sample.gyro_u_radps[i] = (int32_t)sys_get_le32(&data[16 + 4 * i]);
	}
	return 0;
}
