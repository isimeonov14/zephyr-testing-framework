# IMU application

Reads an LSM6DSO sensor through the reusable [IMU module](modules/imu/README.md) and prints
each sample on the console.

| File | Responsibility |
| --- | --- |
| `src/main.c` | Start the application |
| `src/application.c` | Check the sensor's identity, read samples, handle failures, print output |
| `modules/imu` | Read and format samples, independent of the application |
| `app.overlay` | Sensor wiring and settings |
| `Kconfig` | Application options |

## Behavior

1. Read the sensor's `WHO_AM_I` register. Stop with an error if it is not an LSM6DSO.
2. Read and print a sample, then wait `CONFIG_IMU_APP_SAMPLE_PERIOD_MS` (default 1000 ms).
3. Stop after `CONFIG_IMU_APP_MAX_FAILURES` failed reads in a row (default 3). A good sample
   resets the count.

The system test checks the console lines `IMU_SYS_TEST_START`, `WHO_AM_I`, `IMU_INIT_OK` and
`IMU_SAMPLE_OK`, so update `tests/system/renode/imu.robot` if you change them.
