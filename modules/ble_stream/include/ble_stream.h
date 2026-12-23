/**
 * @file
 * @brief Stream small packets between two devices over Bluetooth LE.
 * @defgroup ble_stream BLE stream
 *
 * The sender advertises, and the receiver connects to it and subscribes. Both
 * recover from a lost connection on their own. The link is not encrypted.
 * @{
 */
#ifndef BLE_STREAM_H_
#define BLE_STREAM_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Largest packet in bytes. */
#define BLE_STREAM_MAX_LEN 62

/**
 * @brief Start Bluetooth and advertise (sender role).
 *
 * Returns immediately. Startup continues in the background, and later errors
 * are logged. Call once.
 *
 * @retval 0 Startup has begun.
 * @return Negative errno if Bluetooth cannot start.
 */
int ble_stream_sender_start(void);

/**
 * @brief Send one packet to the receiver (sender role).
 *
 * Never waits. Call from one thread at a time. A packet that cannot be sent is
 * dropped, so number the packets if the receiver must detect losses.
 *
 * @param data Packet contents, copied before the function returns.
 * @param len Packet length, 1 to @ref BLE_STREAM_MAX_LEN bytes.
 * @retval 0 Packet accepted. Delivery is not confirmed.
 * @retval -EINVAL NULL data or invalid length.
 * @retval -ENOTCONN No receiver is listening.
 * @retval -EBUSY The previous packet is still being processed.
 */
int ble_stream_send(const void *data, size_t len);

/**
 * @brief Called for each received packet, on a Bluetooth thread.
 *
 * Return quickly: Bluetooth is paused until this function returns.
 *
 * @param data Packet contents, valid only during the call.
 * @param len Packet length in bytes.
 */
typedef void (*ble_stream_received_t)(const uint8_t *data, size_t len);

/**
 * @brief Start Bluetooth and connect to the first sender found (receiver role).
 *
 * Returns immediately. Startup continues in the background, and later errors
 * are logged. Call once.
 *
 * @param received Function to call for each packet.
 * @retval 0 Startup has begun.
 * @retval -EINVAL NULL function.
 * @return Other negative errno if Bluetooth cannot start.
 */
int ble_stream_receiver_start(ble_stream_received_t received);

#ifdef __cplusplus
}
#endif

#endif /* BLE_STREAM_H_ */
/** @} */
