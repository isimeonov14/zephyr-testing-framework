# LSM6DSO application

This application demonstrates the reusable [IMU module](modules/imu/README.md)
on the repository's nRF52840 Renode target.

| Component | Responsibility |
| --- | --- |
| `src/main.c` | Enter the application lifecycle |
| `include/application.h` | Declare the application entry point, `app_run()` |
| `src/application.c` | Select `imu0`, check identity, poll samples, handle failures, and print output |
| `modules/imu` | Serialized generic sensor acquisition and portable formatting |
| `app.overlay` | Board wiring and driver hardware settings |
| `Kconfig` | Application timing, failure threshold and logging level |

Board selection, identity checks, and sample output are private helpers in
`application.c`. Only `app_run()` is exposed to `main.c` through the application's
`include/` directory. CMake adds this directory to the application's header search path.

Reuse the module via `<imu.h>`. Its public interface,
sources, Kconfig, CMake registration, and tests travel together in `modules/imu`.

## Behavior

The application checks identity before starting acquisition. The main thread owns
the context and loop. The default delay is 1000 ms after each completed iteration;
this is not the sensor's ODR or a precise 1 Hz scheduling guarantee.

Reads use `imu_read()` and only complete samples are printed. After three
consecutive read failures, the application logs the fault and returns the error
from `main()`; it does not reset the board. A success resets the counter. Set
`CONFIG_IMU_APP_SAMPLE_PERIOD_MS`, `CONFIG_IMU_APP_MAX_FAILURES` and
`CONFIG_IMU_APP_LOG_LEVEL` to adjust application policy. Fatal startup errors also
return a negative result instead of appearing successful. Zephyr main-thread
termination is not a host process exit status or a system shutdown.

`printk()` is deliberately confined to the existing test/telemetry protocol;
diagnostic messages use Zephyr logging. Existing `IMU_*`, `WHO_AM_I`, `accel:` and
`gyro :` markers are retained for `tests/system/renode/imu.robot`.

## Build and validate

Follow [building](../docs/building.md) for the firmware and
[testing](../docs/testing.md) for Linux/Docker module tests. Build commands use
the west workspace root and write firmware to `build/app` on the host or
`build/container/app` in the Dev Container. The repository manifest pins the NCS
revision used by the container environment.

The [Unity/CMock examples](tests/unity_cmock/README.md) test formatting, direct
Zephyr I2C calls, sample output, and application failure policy on `native_sim`.

For another board, supply its overlay and supported driver. To reuse with another
IMU model, retain the generic module and replace this example's LSM6DSO-specific
identity diagnostic and telemetry banner. The module requires both accelerometer
and gyroscope XYZ channels; it does not configure the device itself.

The [documentation guide](../docs/documentation.md) describes Doxygen generation.
Sensor electrical
behavior, real-hardware timing and power consumption still require hardware
validation before a product release.
