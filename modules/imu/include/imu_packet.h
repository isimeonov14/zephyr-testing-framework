/**
 * @file
 * @brief Pack a numbered IMU sample into bytes for transfer to another device.
 * @ingroup portable_imu
 */
#ifndef PORTABLE_IMU_IMU_PACKET_H_
#define PORTABLE_IMU_IMU_PACKET_H_

#include <imu.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Packet size: sequence number and six axes, 4 bytes each, little-endian. */
#define IMU_PACKET_SIZE 28

/** @brief Sample with a sequence number that reveals lost samples. */
struct imu_packet {
	/** Increases by one for every sample. */
	uint32_t sequence;
	/** Sample in the units defined by struct imu_sample. */
	struct imu_sample sample;
};

/**
 * @brief Convert a packet to bytes.
 * @param packet Packet to convert.
 * @param out Destination.
 */
void imu_packet_encode(const struct imu_packet *packet, uint8_t out[IMU_PACKET_SIZE]);

/**
 * @brief Convert received bytes to a packet.
 * @param packet Destination, unchanged on error.
 * @param data Received bytes.
 * @param len Number of received bytes.
 * @retval 0 Packet converted.
 * @retval -EINVAL NULL argument or wrong length.
 */
int imu_packet_decode(struct imu_packet *packet, const uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* PORTABLE_IMU_IMU_PACKET_H_ */
