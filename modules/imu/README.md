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

## Logging

The module logs as `portable_imu` and follows `CONFIG_LOG_DEFAULT_LEVEL`. To change only this
module, set for example `CONFIG_PORTABLE_IMU_LOG_LEVEL_DBG=y`. Errors are always returned to the
caller, so the module also works with `CONFIG_LOG=n`.

## Sending samples to another device

`imu_packet.h` packs a sample and a sequence number into 28 bytes. Enable it with
`CONFIG_IMU_PACKET=y`; it needs neither a sensor nor `CONFIG_PORTABLE_IMU`.

## Tests

The unit test in `tests/unit/imu` and the integration test in
`tests/integration/imu` cover this module. Copy them along with it and adjust the module
path in their `CMakeLists.txt`. See [Writing tests](../../docs/testing.md).
