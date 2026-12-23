/**
 * @file
 * @brief Portable six-axis IMU acquisition and fixed-point formatting.
 * @defgroup portable_imu Portable IMU
 * @{
 */
#ifndef PORTABLE_IMU_IMU_H_
#define PORTABLE_IMU_IMU_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <zephyr/device.h>
#include <zephyr/kernel.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Complete sample in the sensor's native X, Y, Z coordinate frame. */
struct imu_sample {
	/** Acceleration in micro-metres per second squared, ordered X, Y, Z. */
	int32_t accel_u_ms2[3];
	/** Angular velocity in micro-radians per second, ordered X, Y, Z. */
	int32_t gyro_u_radps[3];
};

/**
 * @brief Caller-owned context; zero-initialize before imu_init().
 *
 * Members are implementation state and must not be accessed by callers.
 * Keep the context and device alive for all calls. Do not copy an initialized
 * context. Use exactly one context per physical sensor and route all fetch/get
 * operations through it: the lock cannot protect external driver accesses.
 */
struct imu_context {
	/** @cond INTERNAL */
	const struct device *device;
	struct k_mutex lock;
	bool initialized;
	/** @endcond */
};

/**
 * @brief Bind a context to a ready Zephyr sensor device.
 *
 * Call from thread context, once, before publishing the context to readers.
 * Initialization is not concurrent with any other operation on this context.
 * This does not change ODR, range, power state, or calibration. The device must
 * implement sample_fetch and channel_get for ACCEL_XYZ and GYRO_XYZ; unsupported
 * channels are reported by imu_read(). Failed initialization may be retried.
 *
 * @param context Zero-initialized, caller-owned context.
 * @param device Device implementing the Zephyr sensor API.
 * @retval 0 Context initialized.
 * @retval -EINVAL NULL argument.
 * @retval -EWOULDBLOCK Called from ISR context.
 * @retval -EALREADY Context already initialized; binding is unchanged.
 * @retval -ENODEV Device is not ready.
 * @return Other negative errno from mutex initialization.
 */
int imu_init(struct imu_context *context, const struct device *device);

/**
 * @brief Fetch and convert one complete accelerometer/gyroscope sample.
 *
 * Thread-safe for readers sharing a context. Blocks while another read is in
 * progress and during synchronous driver I/O; no timeout or sampling thread is
 * provided. Call only from thread context. The output belongs to the caller and
 * must not be shared concurrently. It is unchanged on any error. A successful
 * fetch provides driver-defined coherence, not guaranteed simultaneous sampling
 * of both physical sensors. No allocation or retry is performed.
 *
 * @param context Initialized context.
 * @param sample Destination for the complete sample.
 * @retval 0 Complete sample returned.
 * @retval -EINVAL NULL argument.
 * @retval -EACCES Context has not been initialized.
 * @retval -EWOULDBLOCK Called from ISR context.
 * @retval -ERANGE A converted value does not fit in int32_t.
 * @return Other negative errno propagated from the driver or mutex.
 */
int imu_read(struct imu_context *context, struct imu_sample *sample);

/** Buffer size including NUL, sufficient for any int32_t micro-unit value. */
#define IMU_FORMAT_MICRO_SIZE 13

/**
 * @brief Format micro-units as signed decimal with six fractional digits.
 *
 * For example, -1 becomes "-0.000001". Reentrant with independent output
 * buffers; uses no heap or floating-point arithmetic. Always included with
 * the IMU module.
 *
 * @param value Signed value in micro-units.
 * @param out Caller-owned writable buffer. Unchanged on error.
 * @param len Buffer capacity in bytes, including the terminating NUL.
 * @retval 0 Complete NUL-terminated result written.
 * @retval -EINVAL NULL buffer or zero capacity.
 * @retval -ENOSPC Capacity is insufficient; no partial output is written.
 */
int imu_format_micro(int32_t value, char *out, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* PORTABLE_IMU_IMU_H_ */
/** @} */
