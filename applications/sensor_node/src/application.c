/** @file
 * @brief Sensor identity check, sample output, and polling loop.
 */
#include "application.h"

#include <errno.h>
#include <imu.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>

LOG_MODULE_REGISTER(imu_app, CONFIG_IMU_APP_LOG_LEVEL);

#define IMU_NODE DT_ALIAS(imu0)
#if !DT_NODE_HAS_STATUS(IMU_NODE, okay)
#error "Provide an enabled imu0 devicetree alias"
#endif

#define LSM6DSO_WHO_AM_I_REG 0x0f
#define LSM6DSO_WHO_AM_I_VALUE 0x6c

static const struct device *const imu_device = DEVICE_DT_GET(IMU_NODE);
static const struct i2c_dt_spec imu_bus = I2C_DT_SPEC_GET(IMU_NODE);

/** @brief Read and validate the LSM6DSO identity before sampling.
 * @param identity Output register value, unchanged if the bus read fails.
 * @return 0 on match, -EINVAL for NULL, -ENODEV for unavailable hardware or
 *         wrong identity, or a negative bus error. Thread context only.
 */
static int check_identity(uint8_t *identity)
{
	uint8_t value;
	int rc;

	if (identity == NULL) {
		return -EINVAL;
	}

	if (!device_is_ready(imu_device) || !i2c_is_ready_dt(&imu_bus)) {
		return -ENODEV;
	}

	// Read the WHO_AM_I register from the LSM6DSO sensor over I2C
	rc = i2c_reg_read_byte_dt(&imu_bus, LSM6DSO_WHO_AM_I_REG, &value);
	if (rc != 0) {
		return rc;
	}

	*identity = value;

	return value == LSM6DSO_WHO_AM_I_VALUE ? 0 : -ENODEV;
}

/** @brief Format both XYZ triplets and emit the Robot console protocol.
 * @param sample Borrowed sample, consumed synchronously in thread context.
 * @return 0 on successful formatting, -EINVAL for NULL, or formatting errno.
 *         Console delivery itself cannot be acknowledged by printk().
 */
static int print_sample(const struct imu_sample *sample)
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

int app_run(void)
{
	struct imu_context context = {0};
	unsigned int failures = 0;
	uint8_t identity = 0;
	int rc;

	/* These console markers are the existing Robot acceptance-test protocol. */
	printk("IMU_SYS_TEST_START board=%s sensor=LSM6DSO bus=I2C\n", CONFIG_BOARD);

	rc = check_identity(&identity);
	if (rc != 0) {
		printk("IMU_IDENTITY_FAIL rc=%d whoami=0x%02x\n", rc, identity);
		LOG_ERR("IMU identity check failed (%d)", rc);
		return rc;
	}

	rc = imu_init(&context, imu_device);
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

		rc = print_sample(&sample);
		if (rc != 0) {
			LOG_ERR("Sample formatting failed (%d)", rc);
			return rc;
		}
	}
}
