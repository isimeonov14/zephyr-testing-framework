# IMU module tests

This suite checks the behavior promised by `imu_init()`, `imu_read()`, and
`imu_format_micro()`. It runs on Zephyr's `native_sim` platform
inside Linux, including the repository's Dev Container. No physical IMU or
Renode emulation is needed.

The tests use **Ztest** to make assertions: each assertion compares what the code
actually did with what the test expects. **Twister** builds and runs the suite
and collects its results. The tests are defined in `src/main.c`.

## What is real and what is replaced?

The actual IMU module, Zephyr sensor API dispatch, mutexes, and threads run in
these tests. Physical sensor hardware is replaced by small, hand-written
**fake sensor drivers** registered with `DEVICE_DEFINE`:

| Device | Purpose |
| --- | --- |
| `imu_fake_first` | Main sensor with configurable acceleration/gyroscope values and injected errors |
| `imu_fake_second` | Independent sensor used to check that contexts do not share device bindings |
| `imu_fake_unready` | Device whose initialization returns `-EIO`, so Zephyr considers it not ready |

The fake driver counts fetch and channel-read calls. Tests can make a particular
operation fail, or make fetching sleep briefly to encourage thread switching.
These are controlled test dependencies, not a model of LSM6DSO registers or I2C.
The suite does not use Unity or CMock.

`setup()` initializes the shared IMU context once. Before each test, `before()`
resets both fake sensors' values, errors, counters, and concurrency flags.
It retains the initialized context and its mutex. Tests that exercise initialization
or a second sensor create their own additional contexts.

## Test configuration

`testcase.yaml` defines one Twister scenario, `portable_imu.acquisition`, using
the `ztest` harness. It always runs **11 test cases**: nine acquisition tests
and two formatting tests. Formatting is part of the module whenever
`CONFIG_PORTABLE_IMU=y`; it needs no separate configuration switch or test variant.
Both formatting tests are compiled unconditionally, so building this suite also
checks that the module supplies the formatting function.

The scenario has a 60-second execution timeout. `integration_platforms` selects
`native_sim` for Twister's integration mode; the commands below select it explicitly
with `-p native_sim`. `CMakeLists.txt` locates the IMU module relative to this test
directory, and `prj.conf` enables Ztest, the sensor API, and the module.

## A few terms used by the tests

- **Micro-units:** integers representing millionths of a unit. For example,
  `1.25 m/s²` becomes `1250000` micro-metres/s². Angular velocity uses
  micro-radians/s. Conversion uses `val1 * 1000000 + val2` from `sensor_value`.
- **Transactional read:** either all six axes are returned successfully, or the
  destination sample stays unchanged. A failed read must not leave a mixture of
  old and new values in the caller's buffer.
- **Error propagation:** returning the driver's error to the caller instead of
  silently ignoring it or replacing it with success.
- **Sentinel:** a recognizable byte pattern used to detect unexpected writes.
  `expect_unchanged()` fills a sample with `0x5a`, saves a copy, and compares every
  byte after an intentionally failed read.

## Individual test cases

### 1. `test_initialization_contract`

Starts with a zero-initialized context and checks the API's basic usage rules:

- A NULL context or device passed to `imu_init()` returns `-EINVAL`.
- Reading before initialization returns `-EACCES`.
- Initializing with the unready device returns `-ENODEV`.
- Retrying with the first, ready sensor succeeds.
- Trying to initialize that context again with the second sensor returns
  `-EALREADY`. A subsequent read still returns the first sensor's X acceleration
  (`1250000`), demonstrating that the rejected call did not change the binding.
- A NULL context or sample passed to `imu_read()` returns `-EINVAL`.

This protects callers from invalid arguments and accidental rebinding, while
allowing recovery from a failed initialization attempt.

### 2. `test_complete_sample_and_units`

Reads the first fake sensor's known values and compares all six output axes:

| Channel | Sensor readings, X / Y / Z | Expected micro-unit integers, X / Y / Z |
| --- | --- | --- |
| Acceleration (m/s²) | `1.25`, `-0.000001`, `-2.5` | `1250000`, `-1`, `-2500000` |
| Angular velocity (rad/s) | `0.000125`, `-1.000001`, `3` | `125`, `-1000001`, `3000000` |

The test also requires exactly one fetch and two channel reads. It checks signed
conversion, axis placement, and that one successful call produces a complete sample.

### 3. `test_fetch_failure_and_recovery`

Makes the initial fetch return `-EIO` (an I/O error). The module must return that
error, leave the output unchanged, and perform **zero** channel reads.
The test then clears the injected error and requires the next read to succeed
using the same context. A failed fetch must not prevent subsequent acquisition.

### 4. `test_accel_failure_is_transactional`

Lets fetching succeed but makes the accelerometer channel return `-ENOTSUP`
(operation not supported). The module must return that error, preserve the
entire output, and perform exactly **one** channel read. It must stop before
attempting the gyroscope channel.

### 5. `test_gyro_failure_is_transactional`

Lets fetching and the accelerometer read succeed, then makes the gyroscope
channel return `-EIO`. Both channel reads occur, but the **entire destination**
must remain unchanged. This is the important partial-success case: valid new
acceleration data must not be published alongside stale gyroscope data.

### 6. `test_conversion_boundaries`

Provides values that convert to the exact signed 32-bit limits:

| Input `sensor_value` | Position | Expected result |
| --- | --- | --- |
| `{2147, 483647}` | Acceleration X | `INT32_MAX` = `2147483647` |
| `{-2147, -483648}` | Gyroscope Z | `INT32_MIN` = `-2147483648` |

The read must succeed and return both exact values. Valid boundary values must
not be rejected or altered during conversion.

### 7. `test_overflow_on_every_axis`

Tests each accelerometer and gyroscope axis with values **one micro-unit beyond**
the maximum and minimum: `{2147, 483648}` and `{-2147, -483649}`.

That is 2 channels × 3 axes × 2 limits = **12 failing reads within one test case**.
Every read must return `-ERANGE` (outside the supported range) and leave the
whole output unchanged. Each axis is restored before testing the next one.
This checks that overflow protection covers every output position.

### 8. `test_independent_instances`

Creates a second context bound to the second fake sensor, whose X acceleration
is set to `42` units. Reading it must return `42000000` micro-units without
fetching the first sensor. Reading the original context afterward must still
return `1250000`. This detects accidental sharing of a device binding between
instances of the module.

### 9. `test_concurrent_readers_are_serialized`

Starts a second thread and has both it and the test thread perform ten reads
through the **same context**. A semaphore coordinates startup. The fake driver
sleeps for 1 ms during each fetch, giving another reader an opportunity to run
while the first transaction is unfinished.

The fake marks a transaction active at fetch and clears it at the gyroscope
read. If another fetch enters while it is active, it sets an overlap flag.
The test requires successful reads, successful thread completion, exactly
20 fetches, and **no overlap**. It checks that the mutex protects the full
fetch/acceleration/gyroscope sequence, not just an individual driver call.
It exercises one deliberately contested scheduling pattern, not every possible
interleaving, and does not measure timing or fairness on hardware.

### 10. `test_format_boundaries`

Eight inputs must produce the exact
expected decimal text, including the sign, leading zero, and six fractional digits:

| Input | Expected string |
| --- | --- |
| `0` | `"0.000000"` |
| `1` | `"0.000001"` |
| `-1` | `"-0.000001"` |
| `1000000` | `"1.000000"` |
| `-1000000` | `"-1.000000"` |
| `999999` | `"0.999999"` |
| `INT32_MIN` | `"-2147.483648"` |
| `INT32_MAX` | `"2147.483647"` |

These examples catch sign handling, decimal placement, zero padding, and integer
limit mistakes. They are representative boundary checks, not every possible input.

### 11. `test_format_capacity_and_arguments`

Checks that a NULL destination or
zero capacity returns `-EINVAL`. It then formats `INT32_MIN`, whose text
`"-2147.483648"` needs **13 bytes**: 12 visible characters and the terminating NUL.

Every capacity from 1 to 12 must return `-ENOSPC` (insufficient space), with the
entire sentinel-filled buffer unchanged. A capacity of exactly 13 must succeed,
produce the expected string, and leave a sentinel byte immediately beyond the
declared capacity untouched. This checks both failure behavior and the exact-fit
case, where an off-by-one write is easy to introduce.

## Run the tests

In the repository's Dev Container, choose **Tasks: Run Task → Container: test
IMU (native_sim)**, or run:

```sh
cd /workspace
west twister -T zephyr-testing-framework/app/modules/imu/tests/acquisition \
  -p native_sim -O zephyr-testing-framework/build/container/tests/imu --inline-logs
```

This runs the full acquisition and formatting suite. In a different Linux west
workspace, adjust the paths accordingly.
The module tests do not run through the application-level `scripts/run-demo.sh`;
that script selects the separate Renode/Robot system test.

## Read the results

Under `build/container/tests/imu/`, relative to the repository:

- `twister.json` contains scenario and individual test-case results.
- `twister.xml` provides JUnit results for reporting tools.
- `twister.log` records discovery, build, and execution activity.
- Per-scenario `build.log` and `handler.log` files explain compiler failures and
  runtime assertions. Successful assertions are normally silent; failures identify
  the check that did not match expectations.

A successful run should report **1 passed configuration and 11 passed test cases**.
A build-only result is not evidence that assertions ran.
The 12 overflow attempts and eight formatting examples are loops inside test
functions, so they do not each become separate Twister test cases.

## Scope and limitations

These tests verify module behavior against controlled dependencies. They do not
verify physical sensor accuracy, bus wiring, the LSM6DSO driver's register
implementation, or real-time performance. Those need separate system or hardware
tests. The suite also does not currently exercise calls from ISR context, inject
mutex API failures, or assert logging output. Passing these cases is useful
evidence for the covered contracts, not exhaustive verification of every API path.

See the [module contracts](../../README.md) and the repository's
[testing guide](../../../../../docs/testing.md) for the broader testing structure.
