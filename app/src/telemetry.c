/** @file
 * @brief Human-readable fixed-point sample output.
 */
#include "telemetry.h"

#include <errno.h>
#include <imu/format.h>
#include <zephyr/sys/printk.h>

int app_telemetry_sample(const struct imu_sample *sample)
{
	char accel[3][IMU_FORMAT_MICRO_SIZE];
	char gyro[3][IMU_FORMAT_MICRO_SIZE];
	int rc;

	if (sample == NULL) {
		return -EINVAL;
	}

	for (size_t i = 0; i < 3; ++i) {
		// Acceleration
		rc = imu_format_micro(sample->accel_u_ms2[i], accel[i], sizeof(accel[i]));
		if (rc != 0) {
			return rc;
		}

		// Angular velocity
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
