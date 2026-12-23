/** @file
 * @brief Sender: check the results of ble_stream_send() before, during and after streaming.
 */
#include <errno.h>
#include <string.h>

#include <babblekit/testcase.h>
#include <ble_stream.h>
#include <zephyr/kernel.h>

#include "test.h"

void run_test(void)
{
	uint8_t packet[BLE_STREAM_MAX_LEN + 1] = {0};
	int64_t start;
	int rc;

	TEST_START("sender");

	TEST_ASSERT(ble_stream_send(NULL, 1) == -EINVAL, "NULL data was accepted");
	TEST_ASSERT(ble_stream_send(packet, 0) == -EINVAL, "Empty packet was accepted");
	TEST_ASSERT(ble_stream_send(packet, sizeof(packet)) == -EINVAL, "Long packet was accepted");
	TEST_ASSERT(ble_stream_send(packet, 1) == -ENOTCONN, "Sent without a receiver");

	TEST_ASSERT(ble_stream_sender_start() == 0, "Sender did not start");

	/* Every byte of a packet holds the packet's number. */
	while (ble_stream_send(packet, BLE_STREAM_MAX_LEN) == -ENOTCONN) {
		k_sleep(K_MSEC(10));
	}
	for (int number = 1; number < PACKET_COUNT; ++number) {
		k_sleep(K_MSEC(100));
		memset(packet, number, sizeof(packet));
		rc = ble_stream_send(packet, BLE_STREAM_MAX_LEN);
		TEST_ASSERT(rc == 0, "Packet %d was not sent (%d)", number, rc);
	}

	/* Simulated time advances only while a thread waits. */
	k_sleep(K_MSEC(100));
	start = k_uptime_ticks();
	for (int i = 0; i < 100; ++i) {
		rc = ble_stream_send(packet, BLE_STREAM_MAX_LEN);
		TEST_ASSERT(rc == 0 || rc == -EBUSY, "Unexpected result %d", rc);
	}
	TEST_ASSERT(k_uptime_ticks() == start, "Sending too fast must not wait");

	TEST_PASS("sender");
}
