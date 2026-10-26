/** @file
 * @brief Locale-independent fixed-point formatting.
 * @ingroup portable_imu
 */
#ifndef PORTABLE_IMU_FORMAT_H_
#define PORTABLE_IMU_FORMAT_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Buffer size including NUL, sufficient for any int32_t micro-unit value. */
#define IMU_FORMAT_MICRO_SIZE 13

/**
 * @brief Format micro-units as signed decimal with six fractional digits.
 *
 * For example, -1 becomes "-0.000001". Reentrant with independent output
 * buffers; uses no heap or floating-point arithmetic. Available in Zephyr when
 * CONFIG_PORTABLE_IMU_FORMAT is enabled, or as standalone ISO C source.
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

#endif /* PORTABLE_IMU_FORMAT_H_ */
