/** @file
 * @brief Bounded decimal formatting independent of libc printf options.
 */
#include <imu/format.h>

#include <errno.h>
#include <string.h>

int imu_format_micro(int32_t value, char *out, size_t len)
{
	char buffer[IMU_FORMAT_MICRO_SIZE];
	char *cursor = buffer + sizeof(buffer);
	uint32_t magnitude = value < 0 ? (uint32_t)(-(int64_t)value) : (uint32_t)value;
	size_t size;

	// Check for invalid output buffer or zero length
	if (out == NULL || len == 0) {
		return -EINVAL;
	}

	*--cursor = '\0';
	for (size_t i = 0; i < 6; ++i) {
		*--cursor = (char)('0' + magnitude % 10);
		magnitude /= 10;
	}

	*--cursor = '.';
	do {
		*--cursor = (char)('0' + magnitude % 10);
		magnitude /= 10;
	} while (magnitude != 0);
	if (value < 0) {
		*--cursor = '-';
	}

	size = (size_t)(buffer + sizeof(buffer) - cursor);
	if (size > len) {
		return -ENOSPC;
	}

	// Copy the string to the buffer
	memcpy(out, cursor, size);
	return 0;
}
