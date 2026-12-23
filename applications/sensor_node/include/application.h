/** @file
 * @brief Public entry point for the sensor node.
 */
#ifndef IMU_APP_APPLICATION_H_
#define IMU_APP_APPLICATION_H_

/** @brief Start the sensor and BLE, then run the sampling loop on the calling thread.
 * @return Negative errno on initialization, formatting, or repeated acquisition
 *         failure. Does not return during normal operation. Call once from main.
 */
int app_run(void);

#endif /* IMU_APP_APPLICATION_H_ */
