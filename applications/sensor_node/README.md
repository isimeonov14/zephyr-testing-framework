# Sensor node

Reads the IMU at a fixed interval, prints each sample and streams it over BLE.

| File | Responsibility |
| --- | --- |
| `src/main.c` | Start the application |
| `src/application.c` | Read, print and send samples; handle failures |
| `app.overlay` | Sensor wiring and settings (LSM6DSO on I2C) |
| `boards/nrf52_bsim.overlay` | Fake IMU for the BabbleSim board, which has no I2C |
| `Kconfig` | Application options |

## Behavior

- One sample every `CONFIG_IMU_APP_SAMPLE_PERIOD_MS` (default 1000 ms), connected or not.
- Every sample gets a sequence number. A sample that cannot be sent is dropped, not stored.
- If BLE fails to start or disconnects, reading continues.
- Reading stops after `CONFIG_IMU_APP_MAX_FAILURES` failed reads in a row (default 3).

The system test checks the console lines `SENSOR_NODE_START`, `IMU_INIT_OK`, `Advertising` and
`IMU_SAMPLE_OK`, so update `tests/system/sensor_node.robot` if you change them.
