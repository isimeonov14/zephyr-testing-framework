/** @file
 * @brief Sender role: advertise, and notify the subscribed receiver.
 */
#include <errno.h>
#include <string.h>

#include <ble_stream.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/atomic.h>

#include "uuid.h"

LOG_MODULE_REGISTER(ble_stream, CONFIG_BLE_STREAM_LOG_LEVEL);

#define RETRY_DELAY K_SECONDS(1)

/* A notification adds a 3-byte header to the packet. */
BUILD_ASSERT(CONFIG_BT_L2CAP_TX_MTU >= BLE_STREAM_MAX_LEN + 3);

struct packet {
	size_t len;
	uint8_t data[BLE_STREAM_MAX_LEN];
};

K_MSGQ_DEFINE(pending, sizeof(struct packet), 1, sizeof(size_t));
static atomic_t subscribed;

static void subscription_changed(const struct bt_gatt_attr *attr, uint16_t value)
{
	ARG_UNUSED(attr);
	atomic_set(&subscribed, value == BT_GATT_CCC_NOTIFY);
	LOG_INF("Receiver %s", value == BT_GATT_CCC_NOTIFY ? "subscribed" : "unsubscribed");
}

BT_GATT_SERVICE_DEFINE(stream_service,
	BT_GATT_PRIMARY_SERVICE(BLE_STREAM_SERVICE_UUID),
	BT_GATT_CHARACTERISTIC(BLE_STREAM_DATA_UUID, BT_GATT_CHRC_NOTIFY, BT_GATT_PERM_NONE,
			       NULL, NULL, NULL),
	BT_GATT_CCC(subscription_changed, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
);

static const struct bt_data advertisement[] = {
	BT_DATA_BYTES(BT_DATA_FLAGS, BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR),
	BT_DATA_BYTES(BT_DATA_UUID128_ALL, BLE_STREAM_SERVICE_UUID_VAL),
};

static void advertise(struct k_work *work)
{
	int rc = bt_le_adv_start(BT_LE_ADV_CONN_FAST_1, advertisement, ARRAY_SIZE(advertisement),
				 NULL, 0);

	if (rc != 0 && rc != -EALREADY) {
		LOG_ERR("Advertising failed (%d), retrying", rc);
		k_work_schedule(k_work_delayable_from_work(work), RETRY_DELAY);
		return;
	}
	LOG_INF("Advertising");
}
static K_WORK_DELAYABLE_DEFINE(advertise_work, advertise);

/* Bluetooth has released the previous connection, so a new one is possible. */
static void connection_released(void)
{
	k_work_schedule(&advertise_work, K_NO_WAIT);
}

BT_CONN_CB_DEFINE(connection_callbacks) = {
	.recycled = connection_released,
};

static void bluetooth_ready(int err)
{
	if (err != 0) {
		LOG_ERR("Bluetooth startup failed (%d)", err);
		return;
	}
	k_work_schedule(&advertise_work, K_NO_WAIT);
}

int ble_stream_sender_start(void)
{
	return bt_enable(bluetooth_ready);
}

/* bt_gatt_notify() waits for a free buffer, except on the system work queue. */
static void send_pending(struct k_work *work)
{
	struct packet packet;
	int rc;

	ARG_UNUSED(work);
	if (k_msgq_get(&pending, &packet, K_NO_WAIT) != 0) {
		return;
	}
	rc = bt_gatt_notify(NULL, &stream_service.attrs[1], packet.data, packet.len);
	if (rc != 0) {
		LOG_DBG("Packet dropped (%d)", rc);
	}
}
static K_WORK_DEFINE(send_work, send_pending);

int ble_stream_send(const void *data, size_t len)
{
	struct packet packet = {.len = len};

	if (data == NULL || len == 0 || len > sizeof(packet.data)) {
		return -EINVAL;
	}
	if (atomic_get(&subscribed) == 0) {
		return -ENOTCONN;
	}

	memcpy(packet.data, data, len);
	if (k_msgq_put(&pending, &packet, K_NO_WAIT) != 0) {
		return -EBUSY;
	}
	k_work_submit(&send_work);
	return 0;
}
