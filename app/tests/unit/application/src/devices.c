/** @file
 * @brief Devices for the application: an I2C bus backed by a mock, and a sensor.
 */
#include "i2c_bus.h"

static DEVICE_API(i2c, i2c_bus_api) = {
	.transfer = i2c_bus_transfer,
};

DEVICE_DT_DEFINE(DT_NODELABEL(i2c0), NULL, NULL, NULL, NULL, POST_KERNEL,
		 CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &i2c_bus_api);

/* Only passed to the mocked IMU module, so it needs no driver API. */
DEVICE_DT_DEFINE(DT_ALIAS(imu0), NULL, NULL, NULL, NULL, POST_KERNEL,
		 CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, NULL);
