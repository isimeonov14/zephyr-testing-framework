/** @file
 * @brief Board-specific diagnostics kept outside the reusable module.
 */
#include "board.h"

#include <errno.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/i2c.h>

#define IMU_NODE DT_ALIAS(imu0)
#if !DT_NODE_HAS_STATUS(IMU_NODE, okay)
#error "Provide an enabled imu0 devicetree alias"
#endif

#define LSM6DSO_WHO_AM_I_REG 0x0f
#define LSM6DSO_WHO_AM_I_VALUE 0x6c

static const struct device *const imu_device = DEVICE_DT_GET(IMU_NODE);
static const struct i2c_dt_spec imu_bus = I2C_DT_SPEC_GET(IMU_NODE);

const struct device *app_board_imu(void)
{
	return imu_device;
}

int app_board_check_identity(uint8_t *identity)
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

	if (value != LSM6DSO_WHO_AM_I_VALUE) {
		return -ENODEV;
	} else {
		return 0;
	}
}
