/** @file
 * @brief Supply bus and sensor objects without drivers; CMock handles their APIs.
 */
#include <zephyr/device.h>
#include <zephyr/devicetree.h>

DEVICE_DT_DEFINE(DT_ALIAS(imu0), NULL, NULL, NULL, NULL, POST_KERNEL,
		 CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, NULL);

DEVICE_DT_DEFINE(DT_NODELABEL(i2c0), NULL, NULL, NULL, NULL, POST_KERNEL,
		 CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, NULL);
