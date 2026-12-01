# Unity and CMock: from values to application behavior

These examples test the existing formatter and application on Linux `native_sim`.
They use the Unity/CMock integration supplied by the pinned nRF Connect SDK (NCS).
`CONFIG_UNITY=y` brings in both libraries; no separate CMock download, Ceedling
project, or production adapter layer is needed.

Read the examples in this order:

1. `format/src/main.c`: plain Unity assertions against real C code.
2. The `test_identity_*` functions in `application/src/main.c`: direct mocks of
   Zephyr's device and I2C APIs, including returned register data and bus errors.
3. The `test_print_*` and `test_run_*` functions in that file: output buffers,
   interaction expectations, stateful callbacks, and application failure policy.

## Run in the Dev Container

From the repository root:

```sh
west twister -T app/tests/unity_cmock -p native_sim \
  -O build/container/tests/uc --short-build-path --inline-logs
```

Or choose **Terminal: Run Task → Container: test Unity and CMock (native_sim)**.
The image already includes Ruby, Unity, CMock, and the native toolchain.
Run in Linux/Docker, not a Windows-native PowerShell toolchain. No Renode is used.

To run one suite, add `-s application.unity.format` or
`-s application.cmock.behavior`. The corresponding `-T` subdirectory also works.
`--short-build-path` keeps generated build paths manageable on Windows bind mounts.

Reports are under `build/container/tests/uc/`: `twister.json`, `twister.xml`, and
per-scenario `handler.log` (individual Unity test results) and `build.log`.
Repeated runs may archive the old directory with a numbered suffix.

The pinned Zephyr version has no dedicated Unity harness. These scenarios use
Twister's **console** harness, requiring both a zero-failure/zero-ignored Unity
summary and NCS's `PROJECT EXECUTION SUCCESSFUL` marker. Twister reports two
scenarios, not one JUnit case per Unity function. The generated Unity runner and
NCS teardown also make the native process exit unsuccessfully on test failure.

## What is real and what is mocked?

| Suite | Real code | Replaced dependencies |
| --- | --- | --- |
| `format` | `imu_format_micro()` from the normal IMU module, Zephyr kernel, Unity | None; acquisition code is linked as part of the module but is not exercised |
| `application` | `application.c`, its private helpers, `app_run()`, Zephyr kernel and sleeps | `device_is_ready()`, I2C API, IMU module API; application `printk()` calls are captured |

The application suite uses a test-only devicetree sensor at address `0x6a`, under
native_sim's I2C controller node, and dummy bus/sensor device definitions. It needs no LSM6DSO
driver or peripheral model. The production overlay and Robot tests are unchanged.
The test sets the polling delay to 1 ms and the failure threshold to three.

The test includes `application.c` directly to reach its `static` helpers, rather
than exposing those helpers in the production API. This is a deliberate white-box
technique for this small application. CMake must **not** compile that source again.
The `printk` macro substitution is scoped to that inclusion; Unity still prints
to the real console. This checks the application's output strings, not UART delivery.

## 1. Unity assertions with the real formatter

| Test | Setup and expected result |
| --- | --- |
| `test_positive_value_has_six_decimal_places` | Pass `9810000`; assert status zero and the exact string `9.810000`. |
| `test_signed_values_and_integer_limits` | Table of zero, positive/negative micro-units, a negative fractional number, and both signed 32-bit limits; verify each complete string. |
| `test_exact_capacity_keeps_adjacent_byte_unchanged` | Supply exactly nine bytes for `0.000000` plus NUL; a sentinel just beyond that capacity must survive. |
| `test_short_buffer_is_unchanged` | Give the most negative value one byte too little space; expect `-ENOSPC` and compare the entire buffer to its original bytes. |
| `test_invalid_output_arguments` | Pass NULL or zero capacity; expect `-EINVAL` and no buffer modification. |

This deliberately overlaps the module's Ztest formatting coverage to show how
the same contract looks in Unity. It does not replace the module integration tests.

## 2. Direct mocking of Zephyr I2C

`cmock_handle()` processes the SDK's actual `zephyr/device.h` and
`zephyr/drivers/i2c.h`. Nordic's helper prepares their inline/syscall declarations
and generates mocks. The test CMake file excludes macro constructs the parser
mistakes for functions: device declaration/visitor constructs, I2C statistics
macros, and the `init_fn` parameter of an I2C initialization macro. These are
test-local parser settings; no SDK headers are patched. Review them when updating
the SDK pin. The tests call APIs such as:

```c
__cmock_i2c_reg_read_byte_dt_ExpectAndReturn(&imu_bus, 0x0f, NULL, 0);
__cmock_i2c_reg_read_byte_dt_IgnoreArg_value();
__cmock_i2c_reg_read_byte_dt_ReturnThruPtr_value(&supplied);
```

Read this as: expect a read using this bus descriptor and register `0x0f`, return
status zero, and copy `supplied` into the application's output byte. Ignore only
the output pointer's address, because the application allocates it on its own
stack. The register and bus arguments are still checked. Injected values must
remain alive until the mock call consumes them.

| Test | Setup and expected result |
| --- | --- |
| `test_identity_rejects_null_output` | NULL output returns `-EINVAL`; no dependency calls are allowed. |
| `test_identity_rejects_unready_sensor` | Device readiness returns false; expect `-ENODEV`, unchanged output, and no bus access. |
| `test_identity_rejects_unready_bus` | Sensor ready, bus not ready; expect `-ENODEV` without reading a register. |
| `test_identity_propagates_i2c_error` | Register read returns `-EIO`; the same error propagates and the caller's byte stays unchanged. |
| `test_identity_accepts_expected_register_value` | Assert the fixture's bus/address; inject `0x6c`, then expect success and that output byte. |
| `test_identity_rejects_unexpected_register_value` | Inject `0x00` with a successful bus status; expect `-ENODEV`, but preserve the received byte for diagnostics. |

This mock boundary is **`i2c_reg_read_byte_dt()`**. The real helper normally writes
a register address and reads the reply through lower-level I2C calls. Those
internal transactions are bypassed here: these tests do not validate
`i2c_transfer()` message flags, the sensor driver, or physical bus behavior.
The application does not directly write sensor configuration registers, so there
is no artificial register-write production feature solely for a test example.
The existing Renode test covers the real driver/emulated bus path separately.

## 3. Output buffers and application policy

`cmock_handle(imu.h)` replaces the module boundary; its implementation is not
compiled in this suite. `ReturnArrayThruPtr_out()` supplies NUL-terminated strings,
while `ReturnThruPtr_sample()` supplies a whole sample structure.

| Test | Setup and expected result |
| --- | --- |
| `test_print_rejects_null_sample` | NULL returns `-EINVAL`, without formatting or printing anything. |
| `test_print_preserves_axis_order_and_success_marker` | Queue six formatting calls with distinct signed values; verify XYZ placement and exact `accel`, `gyro`, and `IMU_SAMPLE_OK` lines. |
| `test_print_stops_on_acceleration_format_error` | First formatting call fails; propagate the error, make no further calls, and print no partial sample. |
| `test_print_stops_on_gyro_format_error` | First acceleration value succeeds, first gyro value fails; no partial sample is printed. |
| `test_run_stops_after_identity_failure` | Inject an I2C error during startup; initialization and sampling must not occur, and the identity-failure marker appears. |
| `test_run_stops_after_initialization_failure` | Identity succeeds, module initialization fails; return its error and print the initialization-failure marker without sampling. |
| `test_run_stops_at_consecutive_failure_limit` | Queue three read failures; stop on exactly the third, return its error, and print three failure markers with no successful sample. |
| `test_run_success_resets_consecutive_failure_counter` | Callbacks provide error, error, success, error, error, error; the loop must reach all six reads, use the same context, and print one sample before stopping. |
| `test_run_propagates_format_error_without_retry` | Return a complete sample, then fail formatting; propagate that failure immediately instead of treating it as a retryable acquisition error. |

Ordinary expectations fail on unexpected calls, missing calls, wrong arguments,
or the wrong sequence **within a mocked function's queue**. This SDK's default
configuration does not impose a global order between different mocked functions.
The callback example explicitly checks that initialization precedes reads and
that the same context is reused.

`ExpectAnyArgsAndReturn()` is useful when only the response sequence matters;
it intentionally does not check arguments. `Stub()` delegates behavior to a C
callback and bypasses the ordinary expectation queue, so the callback test checks
its own call counts and arguments. It also bounds its sequence: an extra call
fails the assertion instead of allowing an infinite application loop.

The generated runner calls mock initialization, verification, and cleanup around
each test. Keep the generated mock includes directly in the test source so the
runner generator can discover them. Mock files and runners live in the build
directory and should not be committed.

## Where this fits

These examples establish value contracts and application decisions under
controlled dependencies. The module's Ztest suite still exercises real sensor
API dispatch, conversion, and concurrency with fake devices. The Renode/Robot
suite still tests target firmware with the real driver and emulated peripherals.
Neither native tests nor emulation replace electrical or timing tests on hardware.

The NCS integration is SDK-specific; a standalone upstream Zephyr workspace does
not necessarily provide the same `CONFIG_UNITY` and CMake helpers.
See [Nordic's Unity/CMock guide](https://nrfconnectdocs.nordicsemi.com/ncs/latest/nrf/test_and_optimize/test_framework/testing_unity_cmock.html)
for the integration, and the pinned workspace's `nrf/tests/unity/` for the exact
implementation used here.
