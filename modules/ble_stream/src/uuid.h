/** @file
 * @brief Identifiers shared by the sender and the receiver.
 */
#ifndef BLE_STREAM_UUID_H_
#define BLE_STREAM_UUID_H_

#include <zephyr/bluetooth/uuid.h>

#define BLE_STREAM_SERVICE_UUID_VAL \
	BT_UUID_128_ENCODE(0x7a1c0001, 0x5d3e, 0x4b8f, 0x9c62, 0x2f8e41d7b6a0)
#define BLE_STREAM_DATA_UUID_VAL \
	BT_UUID_128_ENCODE(0x7a1c0002, 0x5d3e, 0x4b8f, 0x9c62, 0x2f8e41d7b6a0)

#define BLE_STREAM_SERVICE_UUID BT_UUID_DECLARE_128(BLE_STREAM_SERVICE_UUID_VAL)
#define BLE_STREAM_DATA_UUID    BT_UUID_DECLARE_128(BLE_STREAM_DATA_UUID_VAL)

#endif /* BLE_STREAM_UUID_H_ */
