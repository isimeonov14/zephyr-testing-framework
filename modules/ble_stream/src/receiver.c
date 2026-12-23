/** @file
 * @brief Receiver role: scan for a sender, connect and subscribe.
 */
#include <errno.h>
#include <string.h>

#include <ble_stream.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "uuid.h"

LOG_MODULE_REGISTER(ble_stream, CONFIG_BLE_STREAM_LOG_LEVEL);

#define RETRY_DELAY K_SECONDS(1)

static void scan(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(scan_work, scan);

static const struct bt_uuid_128 service_uuid = BT_UUID_INIT_128(BLE_STREAM_SERVICE_UUID_VAL);
static const struct bt_uuid_128 data_uuid = BT_UUID_INIT_128(BLE_STREAM_DATA_UUID_VAL);

static ble_stream_received_t packet_received;
static struct bt_conn *connection;
static struct bt_gatt_discover_params discovery;
static struct bt_gatt_discover_params ccc_discovery;
static struct bt_gatt_subscribe_params subscription;

/* Disconnecting restarts the scan, so a failed setup is retried from the start. */
static void give_up(struct bt_conn *conn, const char *step, int err)
{
	LOG_ERR("%s failed (%d), disconnecting", step, err);
	(void)bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
}

static uint8_t notified(struct bt_conn *conn, struct bt_gatt_subscribe_params *params,
			const void *data, uint16_t len)
{
	ARG_UNUSED(conn);
	ARG_UNUSED(params);
	if (data == NULL) {
		return BT_GATT_ITER_STOP;
	}
	packet_received(data, len);
	return BT_GATT_ITER_CONTINUE;
}

static void subscribed(struct bt_conn *conn, uint8_t err, struct bt_gatt_subscribe_params *params)
{
	ARG_UNUSED(params);
	if (err != 0) {
		give_up(conn, "Subscription", err);
		return;
	}
	LOG_INF("Subscribed");
}

static uint8_t discovered(struct bt_conn *conn, const struct bt_gatt_attr *attr,
			  struct bt_gatt_discover_params *params)
{
	int rc;

	ARG_UNUSED(params);
	if (attr == NULL) {
		give_up(conn, "Discovery", -ENOENT);
		return BT_GATT_ITER_STOP;
	}

	subscription = (struct bt_gatt_subscribe_params){
		.notify = notified,
		.subscribe = subscribed,
		.value = BT_GATT_CCC_NOTIFY,
		.value_handle = bt_gatt_attr_value_handle(attr),
		.ccc_handle = BT_GATT_AUTO_DISCOVER_CCC_HANDLE,
		.end_handle = BT_ATT_LAST_ATTRIBUTE_HANDLE,
		.disc_params = &ccc_discovery,
	};
	/* Forget the subscription when the connection ends. */
	atomic_set_bit(subscription.flags, BT_GATT_SUBSCRIBE_FLAG_VOLATILE);

	rc = bt_gatt_subscribe(conn, &subscription);
	if (rc != 0) {
		give_up(conn, "Subscription", rc);
	}
	return BT_GATT_ITER_STOP;
}

static void connected(struct bt_conn *conn, uint8_t err)
{
	int rc;

	if (err != 0) {
		LOG_WRN("Connection failed (0x%02x)", err);
		bt_conn_drop(&connection);
		return;
	}

	LOG_INF("Connected");
	discovery = (struct bt_gatt_discover_params){
		.uuid = &data_uuid.uuid,
		.func = discovered,
		.start_handle = BT_ATT_FIRST_ATTRIBUTE_HANDLE,
		.end_handle = BT_ATT_LAST_ATTRIBUTE_HANDLE,
		.type = BT_GATT_DISCOVER_CHARACTERISTIC,
	};
	rc = bt_gatt_discover(conn, &discovery);
	if (rc != 0) {
		give_up(conn, "Discovery", rc);
	}
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
	ARG_UNUSED(conn);
	LOG_INF("Disconnected (0x%02x)", reason);
	bt_conn_drop(&connection);
}

/* Bluetooth has released the previous connection, so a new one is possible. */
static void connection_released(void)
{
	k_work_schedule(&scan_work, K_NO_WAIT);
}

BT_CONN_CB_DEFINE(connection_callbacks) = {
	.connected = connected,
	.disconnected = disconnected,
	.recycled = connection_released,
};

static bool find_service(struct bt_data *data, void *user_data)
{
	bool *found = user_data;

	if (data->type == BT_DATA_UUID128_ALL && data->data_len == sizeof(service_uuid.val) &&
	    memcmp(data->data, service_uuid.val, sizeof(service_uuid.val)) == 0) {
		*found = true;
	}
	return !*found;
}

static void device_found(const bt_addr_le_t *address, int8_t rssi, uint8_t type,
			 struct net_buf_simple *advertisement)
{
	bool found = false;
	int rc;

	ARG_UNUSED(rssi);
	if (type != BT_GAP_ADV_TYPE_ADV_IND || connection != NULL) {
		return;
	}
	bt_data_parse(advertisement, find_service, &found);
	if (!found) {
		return;
	}

	rc = bt_le_scan_stop();
	if (rc == 0) {
		rc = bt_conn_le_create(address, BT_CONN_LE_CREATE_CONN, BT_LE_CONN_PARAM_DEFAULT,
				       &connection);
	}
	if (rc != 0) {
		LOG_ERR("Connecting failed (%d), retrying", rc);
		k_work_schedule(&scan_work, RETRY_DELAY);
	}
}

static void scan(struct k_work *work)
{
	int rc = bt_le_scan_start(BT_LE_SCAN_PASSIVE, device_found);

	ARG_UNUSED(work);
	if (rc != 0 && rc != -EALREADY) {
		LOG_ERR("Scanning failed (%d), retrying", rc);
		k_work_schedule(&scan_work, RETRY_DELAY);
		return;
	}
	LOG_INF("Scanning");
}

static void bluetooth_ready(int err)
{
	if (err != 0) {
		LOG_ERR("Bluetooth startup failed (%d)", err);
		return;
	}
	k_work_schedule(&scan_work, K_NO_WAIT);
}

int ble_stream_receiver_start(ble_stream_received_t received)
{
	if (received == NULL) {
		return -EINVAL;
	}
	packet_received = received;
	return bt_enable(bluetooth_ready);
}
