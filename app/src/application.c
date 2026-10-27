/** @file
 * @brief Sampling cadence and bounded failure policy.
 */
#include "application.h"
#include "board.h"
#include "telemetry.h"

#include <imu/imu.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>

LOG_MODULE_REGISTER(imu_app, CONFIG_IMU_APP_LOG_LEVEL);

int app_run(void)
{
	struct imu_context context = {0};
	unsigned int failures = 0;
	uint8_t identity = 0;
	int rc;

	/* These console markers are the existing Robot acceptance-test protocol. */
	printk("IMU_SYS_TEST_START board=%s sensor=LSM6DSO bus=I2C\n", CONFIG_BOARD);

	rc = app_board_check_identity(&identity);
	if (rc != 0) {
	    printk("IMU_IDENTITY_FAIL rc=%d whoami=0x%02x\n", rc, identity);
	    LOG_ERR("IMU identity check failed (%d)", rc);
	    return rc;
	}

	rc = imu_init(&context, app_board_imu());
	if (rc != 0) {
	    printk("IMU_INIT_FAIL rc=%d whoami=0x%02x\n", rc, identity);
	    LOG_ERR("IMU startup failed (%d)", rc);
	    return rc;
	}

	printk("WHO_AM_I: 0x%02x\n", identity);
	printk("IMU_INIT_OK\n");

	while (true) {
		struct imu_sample sample;

		k_sleep(K_MSEC(CONFIG_IMU_APP_SAMPLE_PERIOD_MS));
		rc = imu_read(&context, &sample);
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
		
		rc = app_telemetry_sample(&sample);
		if (rc != 0) {
			LOG_ERR("Sample formatting failed (%d)", rc);
			return rc;
		}
	}
}
