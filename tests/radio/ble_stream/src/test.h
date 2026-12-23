/** @file
 * @brief Shared by the sender and the receiver image.
 */
#ifndef TEST_H_
#define TEST_H_

/** Number of packets that must arrive, in order. */
#define PACKET_COUNT 10

/** @brief The checks of this device, implemented in sender.c and receiver.c. */
void run_test(void);

#endif /* TEST_H_ */
