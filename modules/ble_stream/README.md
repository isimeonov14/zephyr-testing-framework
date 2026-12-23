# BLE stream module

Sends small packets from one device to another over Bluetooth LE. It does not know what the
packets contain, so you can use and test it without the IMU or the applications.

| Role | Option | Functions |
| --- | --- | --- |
| Sender | `CONFIG_BLE_STREAM_SENDER=y` | `ble_stream_sender_start()`, `ble_stream_send()` |
| Receiver | `CONFIG_BLE_STREAM_RECEIVER=y` | `ble_stream_receiver_start()` |

Add the module's path to `EXTRA_ZEPHYR_MODULES`, and set `CONFIG_BLE_STREAM=y` and one role in
`prj.conf`.

- **Connecting is automatic.** The sender advertises, and the receiver connects to the first
  sender it finds. Both start again after a lost connection.
- **Sending never waits.** A packet that cannot be sent is dropped. Number your packets if the
  receiver must detect losses.
- **The data is not protected.** There is no pairing or encryption, so anyone nearby can connect
  and read it. Add both before sending private data.
- **One receiver at a time**, and at most `BLE_STREAM_MAX_LEN` (62) bytes per packet.

The radio test in `tests/radio/ble_stream` covers this module. Copy it along with the module.
