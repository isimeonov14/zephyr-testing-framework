# Writing tests

```sh
bash scripts/run-tests.sh                 # all tests
bash scripts/run-tests.sh unit            # one level: unit, integration or system
bash scripts/run-tests.sh unit -v         # extra options go to Twister
```

Reports are in `build/twister/<level>/`: `twister_report.xml` (JUnit), `twister.json`, and a
`build.log` and `handler.log` (console output) for each test.

## Which level?

Use the lowest level that can answer your question. Lower levels are faster and easier to debug.

| You want to test | Level | Example to copy |
| --- | --- | --- |
| A function without dependencies | Unit, Unity | `app/tests/unit/imu_format` |
| Decisions and error handling, with dependencies replaced | Unit, Unity and CMock | `app/tests/unit/application` |
| A module with real threads, mutexes or devices | Integration, Ztest | `app/tests/integration/imu` |
| The complete firmware with its real drivers | System, Renode | `app/tests/system/renode` |

Each unit and integration test is a small Zephyr application:

```text
CMakeLists.txt    What to build and what to mock
prj.conf          Zephyr options
testcase.yaml     How Twister runs it; the tag sets the level
src/main.c        The tests
```

## Unit tests with Unity and CMock

Unity provides the assertions. Every function named `test_*` runs automatically.

```c
void test_rejects_missing_buffer(void)
{
	TEST_ASSERT_EQUAL_INT(-EINVAL, imu_format_micro(0, NULL, 13));
}
```

CMock reads a header and generates a fake version of every function in it. Two lines in
`CMakeLists.txt` set this up:

```cmake
unity_test(src/main.c)       # Build the tests
cmock_mock(path/to/imu.h)    # Generate mock_imu.h
```

Do not also compile the real implementation of a mocked header. The test then decides what
each function returns:

```c
#include "mock_imu.h"

imu_read_ExpectAnyArgsAndReturn(-EIO);    /* Expect one call and return -EIO */
```

A test fails if an expected call is missing or an unexpected call is made. The application
example has one test for each common feature:

| To do this | Use |
| --- | --- |
| Return a chosen value | `f_ExpectAnyArgsAndReturn(value)` |
| Check the arguments too | `f_ExpectAndReturn(args, value)` |
| Ignore one argument | `f_IgnoreArg_name()` |
| Return different values in sequence | Repeat the expectation |
| Fill an output parameter | `f_ReturnThruPtr_name(&value)` |
| Fill an output array | `f_ReturnArrayThruPtr_name(array, length)` |
| Run your own function instead | `f_Stub(function)` |

**Mocking a Zephyr driver:** Zephyr headers contain inline functions and macros that CMock
cannot mock. Mock the driver instead: `src/i2c_bus.h` declares an I2C transfer function, CMock
replaces it, and `src/devices.c` registers it as the I2C bus. The application code is unchanged.

Twister reports each Unity program as one test case. The result of each `test_*` function is
in its `handler.log`.

## Integration tests with Ztest

Ztest is Zephyr's own test framework. The IMU suite runs the real module, kernel mutexes and
threads against fake sensor devices. The fakes return chosen values and errors, so the suite can
check unit conversion, error handling and concurrent access.

## System tests with Renode

Renode emulates the nRF52840 and the sensor, and runs the same firmware you would flash. The
Robot Framework test in `imu.robot` waits for lines on the emulated UART.

- `app/testcase.yaml` connects the firmware to the Robot test.
- `boards/nordic/nrf52840dk/support/` describes the emulated hardware.
- `log.html` in the report folder shows each step of the test.
