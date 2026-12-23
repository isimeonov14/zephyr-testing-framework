# Receiver

Connects to a [sensor node](../sensor_node/README.md) over BLE and prints the samples it receives.
All code is in `src/main.c`.

```text
IMU_RECEIVED seq=12 accel=0,0,9806650 gyro=0,0,0
IMU_LOST count=3
```

Values are in micro-metres per second squared and micro-radians per second. `IMU_LOST` reports
samples missing from the sequence, for example after a lost connection.
