/** @file
 * @brief Application hardware selection and LSM6DSO identity diagnostic.
 */
#ifndef IMU_APP_BOARD_H_
#define IMU_APP_BOARD_H_

#include <stdint.h>
#include <zephyr/device.h>

/** @brief Return the sensor selected by the application's imu0 alias.
 * @return Borrowed static device pointer; readiness is checked by imu_init().
 */
const struct device *app_board_imu(void);

/** @brief Read and validate the LSM6DSO WHO_AM_I register before sampling.
 * @param identity Output register value, unchanged if the bus read fails.
 * @return 0 on match, -EINVAL for NULL, -ENODEV for unavailable hardware or
 *         wrong identity, or a negative bus error. Thread context only.
 */
int app_board_check_identity(uint8_t *identity);

#endif /* IMU_APP_BOARD_H_ */
