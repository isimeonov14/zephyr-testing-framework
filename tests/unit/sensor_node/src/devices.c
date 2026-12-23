/** @file
 * @brief Sensor device without a driver. It is only passed to the mocked IMU module.
 */
#include <zephyr/device.h>
#include <zephyr/devicetree.h>

DEVICE_DT_DEFINE(DT_ALIAS(imu0), NULL, NULL, NULL, NULL, POST_KERNEL,
		 CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, NULL);
