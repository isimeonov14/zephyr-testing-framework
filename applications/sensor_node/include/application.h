/** @file
 * @brief Public entry point for the IMU example application.
 */
#ifndef IMU_APP_APPLICATION_H_
#define IMU_APP_APPLICATION_H_

/** @brief Initialize the sensor and run the polling loop on the calling thread.
 * @return Negative errno on initialization, formatting, or repeated acquisition
 *         failure. Does not return during normal operation. Call once from main.
 */
int app_run(void);

#endif /* IMU_APP_APPLICATION_H_ */
