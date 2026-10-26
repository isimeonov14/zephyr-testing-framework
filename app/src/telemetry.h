/** @file
 * @brief Console protocol used by the application's Renode acceptance tests.
 */
#ifndef IMU_APP_TELEMETRY_H_
#define IMU_APP_TELEMETRY_H_

#include <imu/imu.h>

/** @brief Write both axes triplets and a success marker from thread context.
 * @param sample Borrowed sample, consumed synchronously.
 * @return 0 on successful formatting, -EINVAL for NULL, or formatting errno.
 *         Console delivery itself cannot be acknowledged by printk().
 */
int app_telemetry_sample(const struct imu_sample *sample);

#endif /* IMU_APP_TELEMETRY_H_ */
