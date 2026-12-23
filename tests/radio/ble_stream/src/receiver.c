/** @file
 * @brief Receiver: check that the packets arrive complete and in order.
 */
#include <errno.h>

#include <babblekit/testcase.h>
#include <ble_stream.h>

#include "test.h"

static void check_packet(const uint8_t *data, size_t len)
{
	static int number;

	if (number == PACKET_COUNT) {
		return; /* The sender now sends too fast on purpose, so packets get lost. */
	}

	TEST_ASSERT(len == BLE_STREAM_MAX_LEN, "Packet %d has %u bytes", number, (unsigned int)len);
	for (size_t i = 0; i < len; ++i) {
		TEST_ASSERT(data[i] == number, "Byte %u of packet %d is %u", (unsigned int)i,
			    number, data[i]);
	}

	++number;
	if (number == PACKET_COUNT) {
		TEST_PASS("receiver");
	}
}

void run_test(void)
{
	TEST_START("receiver");
	TEST_ASSERT(ble_stream_receiver_start(NULL) == -EINVAL, "NULL function was accepted");
	TEST_ASSERT(ble_stream_receiver_start(check_packet) == 0, "Receiver did not start");
}
