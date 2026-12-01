# Portable IMU module

A reusable Zephyr library for synchronous six-axis sensor acquisition. It contains
no board aliases, bus register access, sampling thread, sample telemetry, or heap
allocation. It uses the Zephyr sensor API, so I2C and SPI transport and hardware
configuration remain the sensor driver's responsibility.

## Integration

Copy this directory unchanged into another repository, or make it a west project.
The `zephyr/module.yml` registers its CMake and Kconfig files. For a local copy,
append its path **before** `find_package(Zephyr ...)` in the application:

```cmake
list(APPEND EXTRA_ZEPHYR_MODULES "${CMAKE_CURRENT_SOURCE_DIR}/modules/imu")
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
```

Enable `CONFIG_SENSOR=y`, `CONFIG_PORTABLE_IMU=y`, and the appropriate sensor
driver in `prj.conf`. Fixed-point decimal formatting is always included with the
module. Configure wiring, range and hardware ODR in the
application's devicetree according to the selected driver's bindings.

```c
#include <imu.h>
#include <zephyr/devicetree.h>

static struct imu_context imu;

int read_one(struct imu_sample *sample)
{
    /* Initialize once at startup, before calling read_one(). */
    return imu_read(&imu, sample);
}

int initialize_imu(void)
{
    return imu_init(&imu, DEVICE_DT_GET(DT_ALIAS(imu0)));
}
```

The alias above is an application choice. The module accepts a device pointer
and has no devicetree requirement of its own.

The module has one public header, `include/imu.h`, and one implementation file,
`src/imu.c`. Both acquisition and `imu_format_micro()` are declared in that header.
Module CMake adds `include/` to the header search path, so callers use `<imu.h>`.

## Contracts and boundaries

- One zero-initialized context per physical sensor; multiple sensors are supported.
- Initialize once in thread context before readers start. Initialization may be
  retried after failure; repeated successful initialization returns `-EALREADY`.
- The caller owns the context and output storage. Never copy an initialized
  context or mutate its implementation fields. No shutdown is necessary because
  the module owns no thread, heap, or power-management reference.
- Concurrent reads through one context are serialized across fetch and both
  channel reads. Other code must not access the same driver's sample cache
  directly. Initialization and external driver configuration are not concurrent.
- A successful read commits both complete XYZ triplets. Any error leaves the
  output unchanged. Errors propagate without hidden retries.
- Signed fixed-point units are micro-metres/s^2 and micro-radians/s; values outside
  int32_t return `-ERANGE`. Axes remain in the sensor's native coordinate frame.
- Drivers must support synchronous sample fetch, ACCEL_XYZ and GYRO_XYZ. Init
  checks readiness; channel support is checked on read. Pass only sensor devices.
- Driver I/O is synchronous, potentially blocking, and has no module-level
  timeout. Reads are thread-only. There is no FIFO, trigger, calibration, fusion,
  timestamp, or promise of simultaneous physical sampling.

A mutex and explicit calls fit the current one-producer application. A dedicated
worker, queue, or zbus channel can be added by an application that needs streaming
or multiple consumers without coupling those policies to sensor acquisition.

## Logging

The Zephyr adapter registers the logging source `portable_imu`. Enable logging
in the consuming application's `prj.conf`:

```ini
CONFIG_LOG=y
CONFIG_LOG_DEFAULT_LEVEL=3
```

By default, the module inherits `CONFIG_LOG_DEFAULT_LEVEL`: 0 disables logging,
1 includes errors, 2 adds warnings, 3 adds information, and 4 adds debug messages.
The current application already enables logging at level 3 (Info).

To override the level for this module only, select one of the generated Kconfig
choices, for example:

```ini
CONFIG_PORTABLE_IMU_LOG_LEVEL_DBG=y
```

Use `_ERR`, `_WRN`, `_INF`, or `_OFF` instead of `_DBG` for other levels; remove
the override or select `CONFIG_PORTABLE_IMU_LOG_LEVEL_DEFAULT=y` to inherit the
application default again. Select only one choice. The derived integer
`CONFIG_PORTABLE_IMU_LOG_LEVEL` is used by the C code; configure the choices
rather than assigning that integer directly. Global logging caps and runtime
filters, if configured by the application, can further restrict output.

Info logs report successful initialization. Error logs report device readiness
and mutex failures. Debug logs identify failed fetches, channel reads, and
out-of-range axes. Successful samples are not logged on every read; the application
owns sample telemetry, retries, and reporting of recurring read failures.
Return values and the unchanged-output-on-error contract remain the API for
handling failures. The application chooses the logging backend (for example UART).

With `CONFIG_LOG=n`, logging is compiled out and acquisition remains available.
The formatting function does not emit logs or use floating-point arithmetic;
it is built together with acquisition in `imu.c`.

## Tests

`tests/acquisition` is a standalone ztest application with fake sensor devices
registered through Zephyr's device model. Tests cover initialization, error
propagation, unchanged output on failure, signed units, every axis's range limits,
independent instances, concurrent readers, formatting boundaries and capacity.
One Twister scenario runs all 11 acquisition and formatting test cases.
The [test suite README](tests/acquisition/README.md) explains the fake drivers,
each individual test case, expected results, and coverage limitations.

From an initialized west workspace, inside its matching SDK toolchain environment:

```sh
west twister -T zephyr-testing-framework/app/modules/imu/tests/acquisition \
  -p native_sim -O zephyr-testing-framework/build/tests/imu
```

Run these tests in a prepared Linux environment or Linux Docker container.
The command assumes this repository is named `zephyr-testing-framework` in the
west workspace. When copying the module elsewhere, adjust the test and output
paths. The standalone test CMakeLists.txt locates the module relative to itself.
See the repository's [testing guide](../../../docs/testing.md) for prerequisites
and the distinction between module tests and the application system test.

## Doxygen

API comments live in the public headers beside the declarations. The repository's
`docs/Doxyfile` generates documentation for the module and application interfaces
into `docs/_build/html`. See [documentation generation](../../../docs/documentation.md).
Documentation warnings fail generation. The headers document parameters, units,
ownership, errors and threading restrictions. If you extract the module into its
own repository, point that repository's Doxyfile at this module's `include` folder
and `README.md`; the C library does not depend on the documentation build.
